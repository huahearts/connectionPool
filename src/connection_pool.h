#pragma once
#include "connection.h"
#include <atomic>
#include <condition_variable>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

class ConnectionPool {
public:
  ~ConnectionPool();
  static ConnectionPool *getInstance();
  std::shared_ptr<Connection> getConnection();
  bool LoadConfig(const std::string &filename);
  std::string trim(const std::string &str);

private:
  ConnectionPool();
  ConnectionPool(const ConnectionPool &) = delete;
  ConnectionPool(const ConnectionPool &&) = delete;

  ConnectionPool &operator=(const ConnectionPool &) = delete;

  void productConnectionTask(); // 运行在单一线程中，生产者

  void scannerConnectionTask(); // 扫描连接函数

private:
  std::string ip;        // 数据库ip
  unsigned short port;   // 数据库端口
  std::string user;      // 数据库用户名
  std::string password;  // 密码
  std::string db;        // 数据库名
  int initSize;          // 初始化连接数量
  int maxSize;           // 最大连接数量
  int maxIdleTime;       // 连接最大空闲时间
  int connectionTimeout; // 获取连接的超时时间

  std::queue<Connection *> connectionQueue; // 存放连接的队列
  std::mutex queueMutex;                    // 队列的互斥锁
  std::atomic_int connectionCount;          // 当前连接数量
  std::condition_variable cv; // 条件变量 用于连接生产消费者通信

  // 添加关闭标志
  std::atomic_bool isClosed{false};

  // 添加线程成员
  std::thread producerThread;
  std::thread scannerThread;
};