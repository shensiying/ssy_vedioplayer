#include "../../data/verify_code.h"

int main()
{
    // 1. 初始化构造各项数据操作句柄（数据库操作句柄，缓存操作句柄，缓存同步操作句柄）
    ssy_log::logInit();
    
  

    //3. 实例化缓存操作对象
    ssy_redis::redis_settings rsettings = {
        .host = "169.254.128.1",
        .passwd = "123456",
        .connection_pool_size = 5
    };
    auto redis = ssy_redis::RedisFactory::create(rsettings);


    // {
    //     //新增验证码缓存
    //     try {
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::VerifyCodeData cache_vcd(redis);
    //         cache_vcd.insert("code_id_1", "session_id_1", "1357", "ssy@qq.com");
    //     }catch (const vp_error::VPException& e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    // {
    //     //获取验证码缓存
    //     try {
    //         auto rtx = redis->transaction(false, false);
    //         ssy_videoplayer_data::VerifyCodeData cache_vcd(redis);
    //         auto code = cache_vcd.get("code_id_1");
    //         if (!code) {
    //             std::cout << "没找到验证码\n";
    //             return -1;
    //         }
    //         std::cout << code->session_id << std::endl;
    //         std::cout << code->code_id << std::endl;
    //         std::cout << code->code << std::endl;
    //     }catch (const vp_error::VPException &e) {
    //         std::cout << e.what() << std::endl;
    //     }
    // }
    {
        //删除验证码缓存
        try {
            auto rtx = redis->transaction(false, false);
            ssy_videoplayer_data::VerifyCodeData cache_vcd(redis);
            cache_vcd.remove("code_id_1");
        }catch (const vp_error::VPException& e) {
            std::cout << e.what() << std::endl;
        }
    }
    return 0;
}