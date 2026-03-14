#include "util.h"

namespace ssy_util {

std::optional<std::string> JsonUtil::serialize(const Json::Value& val, bool styled) {
    Json::StreamWriterBuilder builder;
    if (!styled) {
        builder["indentation"] = "";
    }

    std::unique_ptr<Json::StreamWriter> swp(builder.newStreamWriter());
    std::stringstream ss;
    int ret = swp->write(val, &ss);
    if (ret != 0) {
        ERR("序列化失败！");
        return std::optional<std::string>();
    }

    return ss.str();
}

std::optional<Json::Value> JsonUtil::unserialize(const std::string& input) {
    Json::CharReaderBuilder builder;
    std::unique_ptr<Json::CharReader> reader(builder.newCharReader());

    Json::Value val;    // 反序列化后的东西放这里
    std::string errs;   // 错误信息放这里

    bool ret = reader->parse(input.c_str(), input.c_str() + input.size(), &val, &errs);
    if (ret == false) {
        ERR("{} 反序列化失败: {}", input, errs);
        return std::optional<Json::Value>();
    }
    
    return val;
}


} // namespace ssy_util