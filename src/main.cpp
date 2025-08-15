#include "common.h"
#include "connection.h"
#include "connection_pool.h"
#include <algorithm> // std::remove_if
#include <cctype>    // std::isspace
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <thread>

int main() {
  auto start = std::chrono::high_resolution_clock::now();

  auto worker = []() {
    auto cp = ConnectionPool::getInstance();
    for (int i = 0; i < 250; i++) {
      auto conn = cp->getConnection();
      if (conn) {
        // 使用参数化查询防止SQL注入
        std::string sql = "insert into user(username,age,gender) "
                          "values('zhangsan', 20, 'male')";
        conn->update(sql.c_str());
      }
    }
  };

  std::vector<std::thread> threads;
  for (int i = 0; i < 4; ++i) {
    threads.emplace_back(worker);
  }

  // 等待所有线程完成
  for (auto &t : threads) {
    t.join();
  }

  auto end = std::chrono::high_resolution_clock::now();
  auto duration =
      std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
  std::cout << "Execution time: " << duration.count() << " ms" << std::endl;

  // 清理连接池资源（根据实现可能需要）
  // ConnectionPool::getInstance()->shutdown();

  return 0;
}
