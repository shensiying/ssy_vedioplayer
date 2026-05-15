#include "svc_rpc.h"
#include "svc_data.h"

#include <base.pb.h>
#include <gflags/gflags.h>
#include <ssy_scaffold/util.h>
#include <ssy_scaffold/log.h>
#include <ssy_scaffold/etcd.h>
#include <ssy_scaffold/mail.h>
#include "svc_server.h"


DEFINE_int32(log_level, 1, "日志等级: 1-debug;2-info;3-warn;4-error; 6-off");
DEFINE_bool(log_async, false, "日志是否异步"); 
DEFINE_string(log_format, "[%H:%M:%S][%-7l]: %v", "日志格式");
DEFINE_string(log_path, "stdout", "日志输出目标");


DEFINE_int32(listen_port, 9002, "用户子服务监听端口");

DEFINE_string(mq_url, "amqp://admin:123456@169.254.128.1:5672/", "消息队列地址");

DEFINE_string(registry_center_addr, "http://169.254.128.1:2379", "注册中心地址");
DEFINE_string(service_name, "user", "服务名称");
DEFINE_string(service_addr, "169.254.128.1:9002", "服务地址");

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
DEFINE_string(delete_cache_queue_info, R"({"exchange": "delete_cache_exchange", "type": "delayed", "queue": "delete_cache_queue", "binding_key": "delete_cache_queue", "delayed_ttl":3})", "删除缓存队列信息");

DEFINE_string(mail_username, "m15667077891@163.com", "邮箱用户名");
DEFINE_string(mail_password, "FJgVb36mCLJbcHgG", "邮箱密码或授权码");
DEFINE_string(mail_url, "smtps://smtp.163.com:465", "邮箱服务器地址");
DEFINE_string(mail_from, "m15667077891@163.com", "发送端邮箱地址信息");



// void get_admin_list_test(ssy_odb::mysql_settings& ms, ssy_redis::redis_settings& rs, ssy_mq::MQClient::ptr& mq) {
//     svc_user::SvcData svc_data(ms, rs, mq); 
//     auto admin_list = svc_data.getAdminList("session_id_3", ssy_videoplayer_data::UserStatus::UNKNOWN, 0, 5);
//     std::cout << "num: " << admin_list->total << std::endl;
    
//     for(auto& user : admin_list->users) {
//         std::cout << "用户角色:" << (int)user.role_type << std::endl;
//         std::cout << user.user->user_id() << std::endl;
//         std::cout << user.user->nickname() << std::endl;
//         std::cout << user.user->email() << std::endl;
//         std::cout << (int)user.user->status() << std::endl;
//         if (user.user->bakname()) std::cout << user.user->bakname().get() << std::endl;
//         if (user.user->phone()) std::cout << user.user->phone().get() << std::endl;
//         if (user.user->avatar()) std::cout << user.user->avatar().get() << std::endl;
//         if (user.user->remark()) std::cout << user.user->remark().get() << std::endl;
//         std::cout << boost::posix_time::to_simple_string(user.user->reg_time()) << std::endl;
//         std::cout << "---------------------------------------\n";
//     }
        
// }

int main(int argc, char *argv[]) {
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

    ssy_mail::mail_settings esettings = {
        .username = FLAGS_mail_username,
        .password = FLAGS_mail_password,
        .url = FLAGS_mail_url,
        .from = FLAGS_mail_from
    };

    svc_user::registry_settings reg_settings = {
        .registry_center_addr = FLAGS_registry_center_addr,
        .service_name = FLAGS_service_name,
        .service_addr = FLAGS_service_addr
     };

    svc_user::UserServerBuilder builder;
    auto server = builder.withListenPort(FLAGS_listen_port)
        .withMqUrl(FLAGS_mq_url)
        .withRegistrySettings(reg_settings)
        .withMysqlSettings(msettings)
        .withRedisSettings(rsettings)
        .withMqDelCacheSettings(FLAGS_delete_cache_queue_info)
        .withMqDelFileSettings(FLAGS_delete_file_queue_info)
        .withEmailSettings(esettings)
        .build();
    //启动服务
    server->start();
    
    
    return 0;
}