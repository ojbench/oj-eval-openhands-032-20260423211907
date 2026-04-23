
#ifndef PYLIST_H
#define PYLIST_H

#include <iostream>
#include <vector>
#include <memory>
#include <variant>
#include <string>

class pylist;

// Element type that can hold either int or pylist
using element_type = std::variant<int, std::shared_ptr<pylist>>;

// Proxy class for operator[] to handle both int and pylist assignment
class pylist_proxy {
private:
    element_type* elem_ptr;
    
public:
    pylist_proxy(element_type* ptr) : elem_ptr(ptr) {}
    
    // Friend function to access private member
    friend std::ostream& operator<<(std::ostream& os, const pylist_proxy& proxy);
    
    // Friend class to access private member
    friend class pylist;
    
    // Conversion to int
    operator int() const {
        if (std::holds_alternative<int>(*elem_ptr)) {
            return std::get<int>(*elem_ptr);
        }
        throw std::runtime_error("Cannot convert pylist to int");
    }
    
    // Conversion to pylist
    operator pylist&() const;
    
    // Assignment from int
    pylist_proxy& operator=(int value) {
        *elem_ptr = value;
        return *this;
    }
    
    // Assignment from pylist
    pylist_proxy& operator=(const pylist& value);
    
    // Assignment from pylist_proxy
    pylist_proxy& operator=(const pylist_proxy& other) {
        if (std::holds_alternative<int>(*other.elem_ptr)) {
            *elem_ptr = std::get<int>(*other.elem_ptr);
        } else {
            *elem_ptr = std::get<std::shared_ptr<pylist>>(*other.elem_ptr);
        }
        return *this;
    }
    
    // Support nested indexing
    pylist_proxy operator[](size_t i);
    
    // Forward append method to underlying pylist
    void append(int x);
    void append(const pylist& x);
    void append(const pylist_proxy& x);
    
    // Forward pop method to underlying pylist
    element_type pop();
};

class pylist {
private:
    std::shared_ptr<std::vector<element_type>> data;
    
public:
    pylist() : data(std::make_shared<std::vector<element_type>>()) {}
    
    // Copy constructor - reference semantics
    pylist(const pylist& other) : data(other.data) {}
    
    // Assignment operator - reference semantics
    pylist& operator=(const pylist& other) {
        data = other.data;
        return *this;
    }
    
    void append(int x) {
        data->push_back(x);
    }
    
    void append(const pylist& x) {
        data->push_back(std::make_shared<pylist>(x));
    }
    
    void append(const pylist_proxy& x) {
        if (std::holds_alternative<int>(*x.elem_ptr)) {
            data->push_back(std::get<int>(*x.elem_ptr));
        } else {
            data->push_back(std::get<std::shared_ptr<pylist>>(*x.elem_ptr));
        }
    }
    
    element_type pop() {
        if (data->empty()) {
            throw std::runtime_error("Cannot pop from empty list");
        }
        element_type result = data->back();
        data->pop_back();
        return result;
    }
    
    pylist_proxy operator[](size_t i) {
        if (i >= data->size()) {
            throw std::out_of_range("Index out of range");
        }
        return pylist_proxy(&(*data)[i]);
    }
    
    const pylist_proxy operator[](size_t i) const {
        if (i >= data->size()) {
            throw std::out_of_range("Index out of range");
        }
        return pylist_proxy(const_cast<element_type*>(&(*data)[i]));
    }
    
    size_t size() const {
        return data->size();
    }
    
    bool empty() const {
        return data->empty();
    }
    
    friend std::ostream& operator<<(std::ostream& os, const pylist& ls);
    
    // Helper function for recursive printing
    void print(std::ostream& os) const {
        os << "[";
        for (size_t i = 0; i < data->size(); ++i) {
            if (i > 0) os << ", ";
            
            if (std::holds_alternative<int>((*data)[i])) {
                os << std::get<int>((*data)[i]);
            } else {
                std::get<std::shared_ptr<pylist>>((*data)[i])->print(os);
            }
        }
        os << "]";
    }
};

// Output stream operator for element_type
inline std::ostream& operator<<(std::ostream& os, const element_type& elem) {
    if (std::holds_alternative<int>(elem)) {
        os << std::get<int>(elem);
    } else {
        os << *std::get<std::shared_ptr<pylist>>(elem);
    }
    return os;
}

// Output stream operator for pylist_proxy
inline std::ostream& operator<<(std::ostream& os, const pylist_proxy& proxy) {
    if (std::holds_alternative<int>(*proxy.elem_ptr)) {
        os << std::get<int>(*proxy.elem_ptr);
    } else {
        os << *std::get<std::shared_ptr<pylist>>(*proxy.elem_ptr);
    }
    return os;
}

// Implementation of pylist_proxy methods that need pylist definition
inline pylist_proxy::operator pylist&() const {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        return *std::get<std::shared_ptr<pylist>>(*elem_ptr);
    }
    throw std::runtime_error("Cannot convert int to pylist");
}

inline pylist_proxy& pylist_proxy::operator=(const pylist& value) {
    *elem_ptr = std::make_shared<pylist>(value);
    return *this;
}

inline pylist_proxy pylist_proxy::operator[](size_t i) {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        return (*std::get<std::shared_ptr<pylist>>(*elem_ptr))[i];
    }
    throw std::runtime_error("Cannot index into int");
}

inline void pylist_proxy::append(int x) {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        std::get<std::shared_ptr<pylist>>(*elem_ptr)->append(x);
    } else {
        throw std::runtime_error("Cannot append to int");
    }
}

inline void pylist_proxy::append(const pylist& x) {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        std::get<std::shared_ptr<pylist>>(*elem_ptr)->append(x);
    } else {
        throw std::runtime_error("Cannot append to int");
    }
}

inline void pylist_proxy::append(const pylist_proxy& x) {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        if (std::holds_alternative<int>(*x.elem_ptr)) {
            std::get<std::shared_ptr<pylist>>(*elem_ptr)->append(std::get<int>(*x.elem_ptr));
        } else {
            std::get<std::shared_ptr<pylist>>(*elem_ptr)->append(*std::get<std::shared_ptr<pylist>>(*x.elem_ptr));
        }
    } else {
        throw std::runtime_error("Cannot append to int");
    }
}

inline element_type pylist_proxy::pop() {
    if (std::holds_alternative<std::shared_ptr<pylist>>(*elem_ptr)) {
        return std::get<std::shared_ptr<pylist>>(*elem_ptr)->pop();
    } else {
        throw std::runtime_error("Cannot pop from int");
    }
}

// Output stream operator
inline std::ostream& operator<<(std::ostream& os, const pylist& ls) {
    ls.print(os);
    return os;
}

#endif //PYLIST_H
