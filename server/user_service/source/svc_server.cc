#include "svc_server.h"

namespace svc_user {
    UserServer::UserServer(const std::shared_ptr<brpc::Server>& server, const ssy_etcd::ServiceProvider::ptr& provider)
        : _server(server)
        , _provider(provider) {}
        
    void UserServer::start() {
        _server->RunUntilAskedToQuit();
    }


    UserServerBuilder& UserServerBuilder::withListenPort(unsigned int listen_port) {
        _listen_port = listen_port;
        return *this;
    }

    UserServerBuilder& UserServerBuilder::withMqUrl(const std::string& mq_url) {
        _mq_url = mq_url;
        return *this;
    }
    
    UserServerBuilder& UserServerBuilder::withRegistrySettings(const registry_settings& reg_settings){
        _reg_settings = reg_settings;
        return *this;
    }

    UserServerBuilder& UserServerBuilder::withMysqlSettings(const ssy_odb::mysql_settings& mysql_settings) {
        _mysql_settings = mysql_settings;
        return *this;
    }
    
    UserServerBuilder& UserServerBuilder::withRedisSettings(const ssy_redis::redis_settings& redis_settings) {
        _redis_settings = redis_settings;
        return *this;
    }

    UserServerBuilder& UserServerBuilder::withMqDelCacheSettings(const std::string& declare_settings) {
        auto delete_queue_info = ssy_util::JsonUtil::unserialize(declare_settings);
        if (!delete_queue_info) {
            ERR("delete_queue_info 格式错误");
            abort();
        }
        _del_cache_settings.exchange = (*delete_queue_info)["exchange"].asString();
        _del_cache_settings.exchange_type = (*delete_queue_info)["type"].asString();
        _del_cache_settings.queue = (*delete_queue_info)["queue"].asString();
        _del_cache_settings.binding_key = (*delete_queue_info)["binding_key"].asString();
        _del_cache_settings.delayed_ttl = (*delete_queue_info)["delayed_ttl"].asInt64() * 1000;
        return *this;
    }

    UserServerBuilder& UserServerBuilder::withMqDelFileSettings(const std::string& declare_settings) {
        auto delete_queue_info = ssy_util::JsonUtil::unserialize(declare_settings);
        if (!delete_queue_info) {
            ERR("delete_queue_info 格式错误");
            abort();
        }
        _del_file_settings.exchange = (*delete_queue_info)["exchange"].asString();
        _del_file_settings.exchange_type = (*delete_queue_info)["type"].asString();
        _del_file_settings.queue = (*delete_queue_info)["queue"].asString();
        _del_file_settings.binding_key = (*delete_queue_info)["binding_key"].asString();
        return *this;
    }
    

    UserServerBuilder& UserServerBuilder::withEmailSettings(const ssy_mail::mail_settings& mail_settings) {
        _mail_settings = mail_settings;
        return *this;
    }
    
    UserServer::ptr UserServerBuilder::build() {
        auto mysql = ssy_odb::DBFactory::mysql(_mysql_settings);
        auto redis = ssy_redis::RedisFactory::create(_redis_settings);

        auto mq_client = ssy_mq::MQFactory::create<ssy_mq::MQClient>(_mq_url);
        auto del_file_publisher = ssy_mq::MQFactory::create<ssy_mq::Publisher>(mq_client, _del_file_settings);
        auto del_cache = std::make_shared<svc_user::CacheDelete>(redis, mq_client, _del_cache_settings);
        
        auto svc_data = std::make_shared<SvcData>(redis, mysql, del_cache);
        auto mail_client = std::make_shared<ssy_mail::MailClient>(_mail_settings);
        auto provider = std::make_shared<ssy_etcd::ServiceProvider>(_reg_settings.registry_center_addr, 
            _reg_settings.service_name, _reg_settings.service_addr);
        
        auto user_service_impl = new UserServiceImpl(svc_data, del_file_publisher, mail_client);
        auto server = std::make_shared<brpc::Server>();
        int ret = server->AddService(user_service_impl, brpc::SERVER_OWNS_SERVICE);
        if (ret == -1) {
            ERR("添加UserServiceImpl失败");
            abort();
        }
        brpc::ServerOptions options;
        options.idle_timeout_sec = -1;
        ret = server->Start(_listen_port, &options);
        if (ret == -1) {
            ERR("启动brpc::Server失败，端口：%d", _listen_port);
            abort();
        }
        //注册服务
        provider->registry();
        auto user_server = std::make_shared<UserServer>(server, provider);
        return user_server;
    }
}