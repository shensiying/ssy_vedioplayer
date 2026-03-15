#include <iostream>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>
#include <functional>


typedef websocketpp::server<websocketpp::config::asio> websocketsvr;
typedef websocketsvr::message_ptr message_ptr;


// websocket连接成功的回调函数
void OnOpen(websocketsvr* server,websocketpp::connection_hdl hdl){
    std::cout<< "连接成功" <<std::endl;
}

// websocket连接关闭的回调函数
void OnClose(websocketsvr* server,websocketpp::connection_hdl hdl){
     std::cout<< "连接关闭" <<std::endl;
}

// websocket连接收到消息的回调函数
void OnMessage(websocketsvr* server, websocketpp::connection_hdl hdl, message_ptr msg){
    std::cout << "收到消息" << msg->get_payload() << std::endl;
    // 收到消息将相同的消息发回给websocket客户端
    server->send(hdl, msg->get_payload(), websocketpp::frame::opcode::text);
}

// websocket连接异常的回调函数
void OnFail(websocketsvr* server, websocketpp::connection_hdl hdl){
    std::cout<< "连接异常" <<std::endl; 
}

// 处理http请求的回调函数 返回一个html欢迎页面
void OnHttp(websocketsvr* server, websocketpp::connection_hdl hdl){
    std::cout<< "处理http请求" <<std::endl;

    websocketsvr::connection_ptr con = server->get_con_from_hdl(hdl);
    const auto& request = con->get_request();
    std::cout << request.get_method() << std::endl;
    std::cout << request.get_uri() << std::endl; 
    for (auto it : request.get_headers()) {
        std::cout << it.first << " = " << it.second << std::endl;
    }
    std::cout << request.get_body() << std::endl;



    std::stringstream ss;
    ss << "<!doctype html><html><head>"
        << "<title>hello websocket</title><body>"
        << "<h1>hello websocketpp</h1>"
        << "</body></head></html>";
    // 构造html响应
    con->set_body(ss.str());
    con->set_status(websocketpp::http::status_code::ok);
}

int main() {
    // 使用websocketpp库创建服务器
    websocketsvr server;

    // 设置websocketpp库的日志级别
    // all表示打印全部级别日志
    // none表示什么日志都不打印
    server.set_access_channels(websocketpp::log::alevel::none);

    /*初始化asio*/
    server.init_asio();    // asio 负责真正的底层网络通信（TCP 连接、监听端口、收发数据、事件轮询）

    // 注册http请求的处理函数
    server.set_http_handler(std::bind(&OnHttp, &server, std::placeholders::_1));
    
    // 注册websocket请求的处理函数
    server.set_open_handler(std::bind(&OnOpen, &server, std::placeholders::_1));
    server.set_close_handler(std::bind(&OnClose, &server, std::placeholders::_1));
    server.set_message_handler(std::bind(&OnMessage,&server, std::placeholders::_1, std::placeholders::_2));
    
    server.listen(9000);
    
    // 开始接收tcp连接
    server.start_accept();
    
    // 开始运行服务器
    server.run();
    
    return 0;
}