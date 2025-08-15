#pragma once
#include <ctime>
#include <mysql.h>
#include <string>

class Connection {
public:
  Connection();
  ~Connection();
  // 连接数据库
  bool connect(std::string ip, unsigned short port, std::string user,
               std::string password, std::string db);
  // 更新操作
  bool update(std::string sql);
  // 查询操作
  MYSQL_RES *query(std::string sql);
  void refreshAliveTime() { aliveTime = clock(); }
  clock_t getAliveTime() const { return clock() - aliveTime; }

private:
  MYSQL *conn;
  clock_t aliveTime; // 记录进入空闲状态后的存活时间
};