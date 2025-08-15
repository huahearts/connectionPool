#include "connection_pool.h"
#include "common.h"
#include "connection.h"
#include <algorithm>
#include <cerrno> // For errno
#include <cstdlib>
#include <cstring> // For strerror
#include <fstream>
#include <iostream>

#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
ConnectionPool::ConnectionPool() : isClosed(false) {
  if (!LoadConfig("../src/mysql.ini")) {
    LOG("LoadConfig failed");
    return;
  }

  LOG("ConnectionPool::ConnectionPool() initSize:" << initSize
                                                   << " maxSize:" << maxSize);
  for (int i = 0; i < initSize; i++) {
    auto p = new Connection();
    p->connect(ip, port, user, password, db);
    p->refreshAliveTime();
    connectionQueue.push(p);
    connectionCount++;
  }
  // 创建线程（不再detach）
  producerThread = std::thread(&ConnectionPool::productConnectionTask, this);
  scannerThread = std::thread(&ConnectionPool::scannerConnectionTask, this);
}

// connection_pool.cpp 改进
ConnectionPool::~ConnectionPool() {
  isClosed = true; // 设置关闭标志

  // 唤醒所有线程
  cv.notify_all();

  // 等待线程结束
  if (producerThread.joinable())
    producerThread.join();
  if (scannerThread.joinable())
    scannerThread.join();

  // 清理所有连接
  while (!connectionQueue.empty()) {
    delete connectionQueue.front();
    connectionQueue.pop();
  }
}
ConnectionPool *ConnectionPool::getInstance() {
  static ConnectionPool instance;
  return &instance;
}

void ConnectionPool::productConnectionTask() {
  while (!isClosed) {
    std::unique_lock<std::mutex> lock(queueMutex);
    cv.wait(lock, [this] {
      return isClosed ||
             (!connectionQueue.empty() && connectionCount < maxSize);
    });
    if (isClosed)
      return;
    if (connectionCount < maxSize) {
      auto p = new Connection();
      p->connect(ip, port, user, password, db);
      p->refreshAliveTime();
      connectionQueue.push(p);
      connectionCount++;
      cv.notify_all();
    }
  }
}

void ConnectionPool::scannerConnectionTask() {
  while (!isClosed) {
    std::this_thread::sleep_for(std::chrono::seconds(maxIdleTime));

    if (isClosed)
      return;

    std::unique_lock<std::mutex> lock(queueMutex);
    std::queue<Connection *> tempQueue;

    // 扫描所有连接
    while (!connectionQueue.empty()) {
      auto p = connectionQueue.front();
      connectionQueue.pop();

      if (connectionCount > initSize && p->getAliveTime() > maxIdleTime) {
        delete p;
        connectionCount--;
      } else {
        tempQueue.push(p);
      }
    }

    // 放回有效连接
    while (!tempQueue.empty()) {
      connectionQueue.push(tempQueue.front());
      tempQueue.pop();
    }
  }
}
std::shared_ptr<Connection> ConnectionPool::getConnection() {
  std::unique_lock<std::mutex> lock(queueMutex);

  // 检查连接池是否已关闭
  if (isClosed) {
    return nullptr;
  }

  if (connectionQueue.empty()) {
    if (cv.wait_for(lock, std::chrono::milliseconds(connectionTimeout),
                    [&] { return !connectionQueue.empty() || isClosed; })) {
      // 检查是否因关闭而唤醒
      if (isClosed) {
        LOG("连接池已关闭，无法获取连接");
        return nullptr;
      }
    } else {
      // 超时处理
      LOG("获取连接超时 (" << connectionTimeout << "ms)");
      return nullptr;
    }
  }

  if (isClosed) {
    LOG("连接池已关闭，无法获取连接");
    return nullptr;
  }

  Connection *rawPtr = connectionQueue.front();
  connectionQueue.pop();

  std::shared_ptr<Connection> sp(rawPtr, [this](Connection *p) {
    std::unique_lock<std::mutex> lock(queueMutex);
    if (!isClosed) {
      p->refreshAliveTime();
      connectionQueue.push(p);
      cv.notify_all();
    } else {
      delete p;
    }
  });

  cv.notify_one();

  return sp;
}
std::string ConnectionPool::trim(const std::string &str) {
  auto start = str.begin();
  while (start != str.end() && std::isspace(*start)) {
    start++;
  }

  auto end = str.end();
  do {
    end--;
  } while (std::distance(start, end) > 0 && std::isspace(*end));

  return std::string(start, end + 1);
}
bool ConnectionPool::LoadConfig(const std::string &filename) {
  std::map<std::string, std::map<std::string, std::string>> config;
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("无法打开文件: " + filename);
  }

  std::string current_section = "global";
  std::string line;

  while (std::getline(file, line)) {
    // 移除行尾的\r（Windows兼容）
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }

    // 跳过空行和注释
    if (line.empty() || line[0] == ';' || line[0] == '#') {
      continue;
    }

    // 处理section
    if (line.front() == '[' && line.back() == ']') {
      current_section = trim(line.substr(1, line.size() - 2));
    }
    // 处理键值对
    else {
      size_t pos = line.find('=');
      if (pos != std::string::npos) {
        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));
        config[current_section][key] = value;
        if (key == "ip") {
          ip = value;
        } else if (key == "port") {
          port = std::atoi(value.c_str());
        } else if (key == "user") {
          user = value;
        } else if (key == "password") {
          password = value;
        } else if (key == "initSize") {
          initSize = std::atoi(value.c_str());
        } else if (key == "maxSize") {
          maxSize = std::atoi(value.c_str());
        } else if (key == "maxIdleTime") {
          maxIdleTime = std::atoi(value.c_str());
        } else if (key == "connectionTimeout") {
          connectionTimeout = std::atoi(value.c_str());
        } else if (key == "db") {
          db = value;
        }
      }
    }
  }
  return true;
}
