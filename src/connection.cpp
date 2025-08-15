#include "connection.h"
#include "common.h"

Connection::Connection() { conn = mysql_init(NULL); }

Connection::~Connection() {
  if (conn)
    mysql_close(conn);
}

bool Connection::connect(std::string ip, unsigned short port, std::string user,
                         std::string password, std::string db) {
  MYSQL *p = mysql_real_connect(conn, ip.c_str(), user.c_str(),
                                password.c_str(), db.c_str(), port, nullptr, 0);
  return p != nullptr;
}

bool Connection::update(std::string sql) {
  if (mysql_query(conn, sql.c_str())) {
    LOG("更新失败:" + std::string(mysql_error(conn)));
    return false;
  }
  return true;
}

MYSQL_RES *Connection::query(std::string sql) {
  if (!mysql_query(conn, sql.c_str())) {
    LOG("查询失败:" + sql);
    return nullptr;
  }

  return mysql_use_result(conn);
}
