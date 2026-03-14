#include <jsoncpp/json/json.h>
#include <iostream>
#include <string>
#include <sstream>

int main() {
    Json::Value root;
    root["name"] = "ssy";
    root["age"] = 18;
    root["gender"] = "male";
    root["lover"].append("ssy");
    root["lover"].append("xyf");
    root["lover"].append("zhy");
    root["lover"].append("hjx");

    std::string str = root.toStyledString();

    std::cout << str << std::endl;

    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());
    std::stringstream ss;
    int ret = writer->write(root, &ss);
    if(ret != 0) {
        std::cout << "write json failed" << std::endl;
    }

    std::string json_str = ss.str();
    std::cout << json_str << std::endl;

    Json::CharReaderBuilder readerBuilder;
    std::unique_ptr<Json::CharReader> reader(readerBuilder.newCharReader());
    Json::Value root2;

    ret = reader->parse(json_str.c_str(), json_str.c_str() + json_str.size(), &root2, nullptr);
    if(ret == false) {
        std::cout << "parse json failed" << std::endl;
        return -1;
    }

    std::cout << root2["name"] << std::endl;
    std::cout << root2["age"] << std::endl;
    std::cout << root2["gender"] << std::endl;
    if(root2["lover"].isArray()) {
        for(int i = 0; i < root2["lover"].size(); i++) {
            std::cout << root2["lover"][i] << std::endl;
        }
    }
    return 0;
}