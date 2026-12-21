#pragma once

#include <chrono>
#include <string>

#include <boost/asio/ip/tcp.hpp>

#include "data_base_pool.h"

class Server {
   public:
    Server(const std::string& address, unsigned short port, DbPool& db);
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;
    void Run();

   private:
    void HandleSession(boost::asio::ip::tcp::socket& socket,
                       std::chrono::steady_clock::time_point deadline);
    DbPool& db_;
    std::string address_;
    unsigned short port_;
};