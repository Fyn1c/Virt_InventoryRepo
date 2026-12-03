#pragma once
#include <cstdlib>
#include <string>
#include <stdexcept>

struct Config {
    std::string host = "0.0.0.0";
    unsigned short port = 8080;
    
    std::string db_host = "localhost";
    std::string db_port = "5432";
    std::string db_name = "postgres";
    std::string db_user = "postgres";
    std::string db_password = "admin";

    static Config from_env() {
        Config cfg;
        if (const char* v = std::getenv("PORT")) {
            std::size_t end=0; int port=std::stoi(v,&end);
            if (end!=std::string(v).size() || port<1 || port>65535) throw std::invalid_argument("Invalid PORT");
            cfg.port=static_cast<unsigned short>(port);
        }
        if (const char* v = std::getenv("DB_HOST")) cfg.db_host = v;
        if (const char* v = std::getenv("DB_PORT")) cfg.db_port = v;
        if (const char* v = std::getenv("DB_NAME")) cfg.db_name = v;
        if (const char* v = std::getenv("DB_USER")) cfg.db_user = v;
        if (const char* v = std::getenv("DB_PASSWORD")) cfg.db_password = v;
        return cfg;
    }

    std::string db_connection_string() const {
        auto quote=[](const std::string& value){
            std::string out="'";
            for(char c:value){if(c=='\\'||c=='\'')out+='\\';out+=c;}
            return out+"'";
        };
        return "host="+quote(db_host)+" port="+quote(db_port)+" dbname="+quote(db_name)+
               " user="+quote(db_user)+" password="+quote(db_password)+" connect_timeout=5";
    }
};
