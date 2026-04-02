#pragma once
#include "util.h"
#include <cpr/response.h>
#include <elasticlient/client.h>

namespace ssy_elastic {

    class Base {
        public:
            using ptr = std::shared_ptr<Base>;

            Base(const std::string& key);

            //向val对象中添加数据：基础类型数据，数组类型数据
            template<typename T>
            void add(const std::string& key, const T& val) {
                _val[key] = val;
            }

            template<typename T>
            void append(const std::string& key, const T& val) {
                _val[key].append(val);
            }

            const std::string& key() const;
            virtual const Json::Value val() const;
            virtual std::string to_string() const;

        protected:
            std::string _key;
            Json::Value _val;
    };

    class Array;
    class Object: public Base {
        public:
            using ptr = std::shared_ptr<Object>;
            
            Object(const std::string& key);
            
            template<typename R>
            std::shared_ptr<R> getElement(const std::string& key) {
                auto it = _subs.find(key);
                if (it == _subs.end()) {
                    return nullptr;
                }
                return std::dynamic_pointer_cast<R>(it->second);
            }

            std::shared_ptr<Object> newObject(const std::string& key);
            std::shared_ptr<Array> newArray(const std::string& key);
            void addElement(const Base::ptr& sub);
            virtual const Json::Value val() const;
            virtual std::string to_string() const;

        private:
            std::unordered_map<std::string, Base::ptr> _subs;
            //Json::Value _val;
    };
    
    class Array: public Base {
        public:
            using ptr = std::shared_ptr<Array>;

            Array(const std::string& key);
            std::shared_ptr<Object> newObject(const std::string& key);
            std::shared_ptr<Array> newArray(const std::string& key);
            void addElement(const Base::ptr& sub);
            virtual const Json::Value val() const;
            virtual std::string to_string() const;
        
        private:
            std::vector<Base::ptr> _subs;
    };

    class Tokenizer : public Object{
        public:
            using ptr = std::shared_ptr<Tokenizer>;

            Tokenizer(const std::string& str);
            void tokenizer(const std::string& t);
            void type(const std::string& type);
    };

    class Analyzer : public Object {
        public:
            using ptr = std::shared_ptr<Analyzer>;
            
            Analyzer();
            Tokenizer::ptr tokenizer(const std::string& tokenizer_name);
    };

    class Analysis : public Object {
        public:
            using ptr = std::shared_ptr<Analysis>;
            Analysis();
            Analyzer::ptr analyzer();
    };

    class Settings : public Object {
        public:
            using ptr = std::shared_ptr<Settings>;
            Settings();
            Analysis::ptr analysis();
    };






} // namespace