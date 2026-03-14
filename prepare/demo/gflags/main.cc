// gflags 使用
// 

#include <gflags/gflags.h>
#include <iostream>
#include <string>

DEFINE_bool(reuse, true, "使用启用地址重用选项");
DEFINE_int32(listen_port, 8080, "监听端口");
DEFINE_string(addr, "0.0.0.0", "监听地址");
DEFINE_double(pai, 3.14, "圆周率");


int main(int argc, char* argv[]) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  std::cout << "reuse: " << FLAGS_reuse << std::endl;
  std::cout << "listen_port: " << FLAGS_listen_port << std::endl;
  std::cout << "addr: " << FLAGS_addr << std::endl;
  std::cout << "pai: " << FLAGS_pai << std::endl;

  return 0;
}