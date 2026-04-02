#include "elastic.h"
#include "util.h"
#include "log.h"
#include <optional>


namespace ssy_elastic {

    Base::Base(const std::string& key) 
        : _key(key) {}

    const std::string& Base::key() const { 
        return _key; 
    }
    const Json::Value Base::val() const { 
        return _val; 
    }
    std::string Base::to_string() const { 
        Json::Value root;
        root[_key] = _val;
        return *ssy_util::JsonUtil::serialize(root, true); 
    }
    
    Object::Object(const std::string& key) 
        : Base(key) {}

    std::shared_ptr<Object> Object::newObject(const std::string& key) {
        Object::ptr sub;
        sub = this->getElement<Object>(key);
        if (sub) {
            return sub;
        }
        sub = std::make_shared<Object>(key);
        this->addElement(sub);
        return sub;
    }
    std::shared_ptr<Array> Object::newArray(const std::string& key) {
        Array::ptr array;
        array = this->getElement<Array>(key);
        if (array) {
            return array;
        }
        array = std::make_shared<Array>(key);
        this->addElement(array);
        return array;
    }

    void Object::addElement(const Base::ptr& sub) {
        _subs[sub->key()] = sub;
    }

    const Json::Value Object::val() const { 
        Json::Value root = _val;                     //将当前val的数据赋值给root
        for (auto& i: _subs) {   //当前对象也可能有自己子对象，把子对象的val拿出来赋值到root
            root[i.first] = i.second->val();
        }
        return root;
    }
    std::string Object::to_string() const {
        Json::Value root = _val; //先拿本身的数据
        for (auto& i: _subs) {   //再拿自己的子对象的数据
            root[i.first] = i.second->val();
        }
        return *ssy_util::JsonUtil::serialize(root, true); 
    }


    Array::Array(const std::string& key): Base(key) {}
    std::shared_ptr<Object> Array::newObject(const std::string& key) {
        auto obj = std::make_shared<Object>(key);
        this->addElement(obj);
        return obj;
    }
    std::shared_ptr<Array> Array::newArray(const std::string& key) {
        auto arr = std::make_shared<Array>(key);
        this->addElement(arr);
        return arr;
    }
    void Array::addElement(const Base::ptr &sub) {
        _subs.push_back(sub);
    }
    const Json::Value Array::val() const {
        Json::Value root = _val;
        for (auto &i: _subs) {
            root.append(i->val());
        }
        return root;
    }
    std::string Array::to_string() const {
        Json::Value root = _val;
        for (auto &i: _subs) {
            root.append(i->val());
        }
        return *ssy_util::JsonUtil::serialize(root, true);
    }

    
    Tokenizer::Tokenizer(const std::string& str)
        : Object(str) 
    {
        this->tokenizer("ik_max_word");
        this->type("custom");
    }
    void Tokenizer::tokenizer(const std::string& t) {
        this->add("tokenizer", t);
    }
    void Tokenizer::type(const std::string& type) {
        this->add("type", type);
    }

    Analyzer::Analyzer()
        : Object("analyzer") {}

    Tokenizer::ptr Analyzer::tokenizer(const std::string& tokenizer_name) {
        Tokenizer::ptr tokenizer;
        tokenizer = this->getElement<Tokenizer>(tokenizer_name);
        if (tokenizer) {
            return tokenizer;
        }
        tokenizer = std::make_shared<Tokenizer>(tokenizer_name);
        this->addElement(tokenizer);
        return tokenizer;
    }
    
    Analysis::Analysis()
        : Object("analysis") {}

    Analyzer::ptr Analysis::analyzer() {
        Analyzer::ptr analyzer;
        analyzer = this->getElement<Analyzer>("analyzer");
        if (analyzer) {
            return analyzer;
        }
        analyzer = std::make_shared<Analyzer>();
        this->addElement(analyzer);
        return analyzer;
    }

    Settings::Settings()
        : Object("settings") {}

    Analysis::ptr Settings::analysis() {
        Analysis::ptr analysis;
        analysis = this->getElement<Analysis>("analysis"); 
        if (analysis) {
            return analysis;
        }
        analysis = std::make_shared<Analysis>();
        this->addElement(analysis);
        return analysis;
    }

} // namespace ssy_elastic