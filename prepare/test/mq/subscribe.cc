#include "../../common/mq.h"
#include "../../common/log.h"

int main() 
{
    ssy_log::logInit();
    // 1. 定义代理服务器URL
    const std::string url = "amqp://admin:123456@169.254.128.1:5672/";
    
    // 2. 定义声明配置信息
    // ssy_mq::declare_settings settings = {
    //     .exchange = "test-exchange",
    //     .exchange_type = "direct",
    //     .queue = "test-queue",
    //     .binding_key = "test-binding-key"
    // };

    ssy_mq::declare_settings settings = {
        .exchange = "delayed-exchange",
        .exchange_type = "delayed",
        .queue = "delayed-queue",
        .binding_key = "delayed-binding-key",
        .delayed_ttl = 3000
    };
    
    // 3. 实例化MQ客户端对象
    auto mq_client = ssy_mq::MQFactory::create<ssy_mq::MQClient>(url);
    
    // 4. 实例化消息订阅者对象
    auto subscriber = ssy_mq::MQFactory::create<ssy_mq::Subscriber>(mq_client, settings);
    
    // 5. 订阅队列消息 
    subscriber->consume([](const char* msg, size_t len) {
        std::cout << "receive msg: " << std::string(msg, len) << std::endl;
    });

    mq_client->wait();

    return 0;
}