#include "../../data/user.h"

int main() {
    // 1. 初始化构造各项数据操作句柄（数据库操作句柄，缓存操作句柄，缓存同步操作句柄）
    ssy_log::logInit();
    //1. 实例化消息队列客户端对象
    const std::string url = "amqp://admin:123456@169.254.128.1:5672/";
    auto mq_client = ssy_mq::MQFactory::create<ssy_mq::MQClient>(url);
    //2. 实例化数据库操作对象
    ssy_odb::mysql_settings msettings = {
        .host = "169.254.128.1",
        .passwd = "123456",
        .db = "vptest",
        .connection_pool_size = 5
    };
    auto mysql = ssy_odb::DBFactory::mysql(msettings);
    //3. 实例化缓存操作对象
    ssy_redis::redis_settings rsettings = {
        .host = "169.254.128.1",
        .passwd = "123456",
        .connection_pool_size = 5
    };
    auto redis = ssy_redis::RedisFactory::create(rsettings);

    auto sync = ssy_videoplayer_data::RemoveCacheFactory::create(mq_client, redis);

    {
        //测试当一个邮箱没有被注册的时候，注册用户，测试的时候测试两次：1-邮箱未注册过；2-邮箱已经注册过
        try {
            odb::transaction mtx(mysql->begin());
            // mtx.tracer(odb::stderr_full_tracer);
            auto rtx = redis->transaction(false, false);
            ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
            bool ret = tbl_ud.isExist("ssy@qq.com");
            if (ret == false) {
                tbl_ud.insert("user_id_1", "ssy@qq.com");
            }else {
                std::cout << "ssy@qq.com 已经注册！\n";
            }
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            std::cout << e.what() << std::endl;
        }
    }
    // {
    //     // 两个测试：1-修改密码； 2-用户名密码检测
    //     try {
    //         odb::transaction mtx(mysql->begin());
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
    //         tbl_ud.updatePasswd("user_id_1", "123456");
    //         tbl_ud.updateNickname("user_id_1", "zhangsan");
    //         tbl_ud.updateAvatar("user_id_1", "avatar_fid_1");
    //         mtx.commit();
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    // {
    //     try {
    //         odb::transaction mtx(mysql->begin());
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
    //         std::cout << tbl_ud.verify("zhangsan", "123456")->user_id() << std::endl;
    //         std::cout << tbl_ud.verify("ssy@qq.com", "123456")->user_id() << std::endl;
    //         std::cout << tbl_ud.verify("ssy@qq.com", "456789") << std::endl;
    //         mtx.commit();
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    // {
    //     try {
    //         odb::transaction mtx(mysql->begin());
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
    //         auto user = tbl_ud.getUser("user_id_1");
    //         if (user) {
    //             std::cout << user->user_id() << std::endl;
    //             std::cout << user->nickname() << std::endl;
    //             std::cout << user->email() << std::endl;
    //             std::cout << (int)user->status() << std::endl;
    //             if (user->bakname()) std::cout << user->bakname().get() << std::endl;
    //             if (user->phone()) std::cout << user->phone().get() << std::endl;
    //             if (user->avatar()) std::cout << user->avatar().get() << std::endl;
    //             if (user->remark()) std::cout << user->remark().get() << std::endl;
    //             std::cout << boost::posix_time::to_simple_string(user->reg_time()) << std::endl;
    //         }else {
    //             std::cout << "未获取到用户信息: " << "user_id_1" << std::endl;
    //         }
    //         mtx.commit();
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    // {
    //     try {
    //         odb::transaction mtx(mysql->begin());
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
    //         std::unordered_set<std::string> id_list = {
    //             "user_id_1",
    //             "user_id_2",
    //             "user_id_3"
    //         };
    //         auto users = tbl_ud.getListById(id_list);
    //         for (auto& user : users) {
    //             if (user.second) {
    //                 std::cout << user.second->user_id() << std::endl;
    //                 std::cout << user.second->nickname() << std::endl;
    //                 std::cout << user.second->email() << std::endl;
    //                 std::cout << (int)user.second->status() << std::endl;
    //                 if (user.second->bakname()) std::cout << user.second->bakname().get() << std::endl;
    //                 if (user.second->phone()) std::cout << user.second->phone().get() << std::endl;
    //                 if (user.second->avatar()) std::cout << user.second->avatar().get() << std::endl;
    //                 if (user.second->remark()) std::cout << user.second->remark().get() << std::endl;
    //                 std::cout << boost::posix_time::to_simple_string(user.second->reg_time()) << std::endl;
    //             }else {
    //                 std::cout << "未获取到用户信息: " << std::endl;
    //             }
    //             std::cout << "---------------------------------------\n";
    //         }
    //         mtx.commit();
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    // {
    //     try {
    //         odb::transaction mtx(mysql->begin());
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
    //         auto users__ = tbl_ud.getIdentifyUserList(ssy_videoplayer_data::UserStatus::ENABLE, ssy_videoplayer_data::IdentifyType::NORMAL, 1, 3);
    //         std::cout << "普通用户总量：" << users__->total << std::endl;
    //         std::cout << users__->users.size() << std::endl;
    //         for (auto& user : users__->users) {
    //             std::cout << "=====================" << std::endl;
    //             std::cout << "用户ID: " << user.user->user_id() << std::endl;
    //             std::cout << (int)user.role_type << std::endl;
    //             std::cout << user.user->nickname() << std::endl;
    //             std::cout << user.user->email() << std::endl;
    //             std::cout << (int)user.user->status() << std::endl;
    //             if (user.user->bakname()) std::cout << user.user->bakname().get() << std::endl;
    //             if (user.user->phone()) std::cout << user.user->phone().get() << std::endl;
    //             if (user.user->avatar()) std::cout << user.user->avatar().get() << std::endl;
    //             if (user.user->remark()) std::cout << user.user->remark().get() << std::endl;
    //             std::cout << boost::posix_time::to_simple_string(user.user->reg_time()) << std::endl;
    //             std::cout << "---------------------------------------\n";
    //         }
    //         mtx.commit();
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    {
        //更新用户状态
        try {
            odb::transaction mtx(mysql->begin());
            auto rtx = redis->transaction(false, false);
            ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
            tbl_ud.updateStatus("user_id_1", ssy_videoplayer_data::UserStatus::ENABLE);

            mtx.commit();
        }catch (const vp_error::VPException& e) {
            std::cout << e.what() << std::endl;
        }
    }
    {
        //判断用户状态
        try {
            odb::transaction mtx(mysql->begin());
            auto rtx = redis->transaction(false, false);
            ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
            std::cout << tbl_ud.isEnable("user_id_1") << std::endl;

            
            mtx.commit();
        }catch (const vp_error::VPException& e) {
            std::cout << e.what() << std::endl;
        }
    }
 
    {
        //通过邮箱获取用户信息
        try {
            odb::transaction mtx(mysql->begin());
            auto rtx = redis->transaction(false, false);
            ssy_videoplayer_data::UserData tbl_ud(mtx, redis, sync);
            auto user = tbl_ud.getUserByEmail("ssy@qq.com");
            if (user) {
                std::cout << user->user_id() << std::endl;
                std::cout << user->nickname() << std::endl;
                std::cout << user->email() << std::endl;
                std::cout << (int)user->status() << std::endl;
                if (user->bakname()) std::cout << user->bakname().get() << std::endl;
                if (user->phone()) std::cout << user->phone().get() << std::endl;
                if (user->avatar()) std::cout << user->avatar().get() << std::endl;
                if (user->remark()) std::cout << user->remark().get() << std::endl;
                std::cout << boost::posix_time::to_simple_string(user->reg_time()) << std::endl;
            }else {
                std::cout << "未获取到用户信息: " << "user_id_1" << std::endl;
            }
            mtx.commit();
        }catch (const vp_error::VPException &e) {
            std::cout << e.what() << std::endl;
        }
    }

    return 0;
}
