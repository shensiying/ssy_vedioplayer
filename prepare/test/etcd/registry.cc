#include "../../common/etcd.h"
#include "../../common/log.h"
#include <iostream>

int main()
{
    ssy_log::logInit();

    //进行服务注册
    const std::string url = "http://169.254.128.1:2379";
    const std::string svc_name = "user";
    const std::string svc_addr = "169.254.128.1:9000";
    // 1. 实例化服务提供者对象
    ssy_etcd::ServiceProvider provider(url, svc_name, svc_addr);
    // 2. 注册服务即可
    provider.registry();
    getchar();


    return 0;
}