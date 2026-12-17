#include <iostream>

#include "config.h"
#include "data_base_pool.h"
#include "server.h"

int main() {
  try {
    const Config config = Config::FromEnv();
    DbPool db(config.DbConnectionString(), 4);
    Server server(config.host, config.port, db);
    server.Run();
  } catch (const std::exception&) {
    // Do not log connection strings, credentials or user-controlled text.
    std::cerr << "Fatal: backend startup or server error\n";
    return 1;
  }
  return 0;
}
