#include <ssy_scaffold/util.h>
#include <ssy_scaffold/log.h>
#include "svc_server.h"


DEFINE_int32(log_level, 1, "日志等级: 1-debug;2-info;3-warn;4-error; 6-off");
DEFINE_bool(log_async, false, "日志是否异步"); 
DEFINE_string(log_format, "[%H:%M:%S][%-7l]: %v", "日志格式");
DEFINE_string(log_path, "stdout", "日志输出目标");


DEFINE_int32(listen_port, 9003, "用户子服务监听端口");

DEFINE_string(mq_url, "amqp://admin:123456@169.254.128.1:5672/", "消息队列地址");
DEFINE_string(es_url, "http://elastic:123456@169.254.128.1:9200/", "搜索引擎服务器地址");

DEFINE_string(registry_center_addr, "http://169.254.128.1:2379", "注册中心地址");
DEFINE_string(service_name, "video", "服务名称");
DEFINE_string(service_addr, "169.254.128.1:9003", "服务地址");

DEFINE_int32(mysql_port, 3306, "mysql端口");
DEFINE_int32(mysql_connection_pool_size, 5, "mysql连接池大小");
DEFINE_string(mysql_host, "169.254.128.1", "mysql服务器地址");
DEFINE_string(mysql_user, "root", "mysql用户名");
DEFINE_string(mysql_passwd, "123456", "mysql密码");
DEFINE_string(mysql_db, "vptest", "mysql数据库名");

DEFINE_int32(redis_port, 6379, "redis端口");
DEFINE_int32(redis_connection_pool_size, 5, "redis连接池大小");
DEFINE_string(redis_host, "169.254.128.1", "redis服务器地址");
DEFINE_string(redis_passwd, "123456", "redis密码");
DEFINE_string(redis_user, "default", "redis用户名");


DEFINE_string(delete_file_queue_info, R"({"exchange": "delete_file_exchange", "type": "direct", "queue": "delete_file_queue", "binding_key": "delete_file_queue"})", "删除文件队列信息");
DEFINE_string(transcode_queue_info, R"({"exchange": "hls_transcode_exchange", "type": "direct", "queue": "hls_transcode_queue", "binding_key": "hls_transcode_queue"})", "视频转码队列信息");
DEFINE_string(cache_sync_queue_info, R"({"exchange": "cache_sync_to_db_exchange", "type": "delayed", "queue": "cache_sync_to_db_queue", "binding_key": "cache_sync_to_db_queue", "delayed_ttl":300})", "缓存同步队列信息");
DEFINE_string(cache_del_queue_info, R"({"exchange": "delete_cache_exchange", "type": "delayed", "queue": "delete_cache_queue", "binding_key": "delete_cache_queue", "delayed_ttl":3})", "删除缓存队列信息");

int main(int argc, char *argv[])
{
    google::ParseCommandLineFlags(&argc, &argv, true);
    ssy_log::LogSettings  lsettings = {
        .async = FLAGS_log_async,
        .level = FLAGS_log_level,
        .format = FLAGS_log_format,
        .path = FLAGS_log_path,
    };
    //初始化全局日志模块
    ssy_log::logInit(lsettings);

    ssy_odb::mysql_settings msettings = {
        .host =     FLAGS_mysql_host,
        .user =     FLAGS_mysql_user,
        .passwd =   FLAGS_mysql_passwd,
        .db =       FLAGS_mysql_db,
        .cset =     "utf8",
        .connection_pool_size = (unsigned int)FLAGS_mysql_connection_pool_size
    };
    
    ssy_redis::redis_settings rsettings = {
        .port = FLAGS_redis_port,
        .host = FLAGS_redis_host,
        .user = FLAGS_redis_user,
        .passwd = FLAGS_redis_passwd,
        .connection_pool_size = (size_t)FLAGS_redis_connection_pool_size
    };

    svc_video::registry_settings reg_settings = {
        .registry_center_addr = FLAGS_registry_center_addr,
        .service_name = FLAGS_service_name,
        .service_addr = FLAGS_service_addr
    };

    svc_video::VideoServerBuilder builder;
    auto server = builder.withListenPort(FLAGS_listen_port)
        .withMqUrl(FLAGS_mq_url)
        .withElasticSettings(FLAGS_es_url)
        .withRegistrySettings(reg_settings)
        .withMysqlSettings(msettings)
        .withRedisSettings(rsettings)
        .withMqDelCacheSettings(FLAGS_cache_del_queue_info)
        .withMqSyncCacheSettings(FLAGS_cache_sync_queue_info)
        .withMqDelFileSettings(FLAGS_delete_file_queue_info)
        .withMqTranscodeSettings(FLAGS_transcode_queue_info)
        .build();
    server->start();
    return 0;
}