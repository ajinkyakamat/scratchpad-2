#include <cstdlib>
#include <iostream>

void sleep() {
    std::cout << "sleep" << std::endl;
}



class Subscription {

    Subscription(void * impl) : m_impl{impl} {}

    void * m_impl;

    template<typename MessageType, char const * const Name>
    friend Subscription make_subscription();

};



class Microros {
public:

    void run() {

        while(true) {

            while(is_connected()){
                sleep();
            }

            if(!init_system()) {
                deinit_system();
                continue;
            }

            if(!init_components()) {
                deinit_system();
                deinit_components();
                continue;
            }


            while(is_connected()) {
                execute();
            }

            deinit_components();
            deinit_system();

        }

    }

private:

    bool init_system() {
        static bool value = true;
        std::cout << "init_system" << std::endl;
        auto ret = value;
        value = false;
        return ret;
    }

    void deinit_system() {
        std::cout << "deinit_system" << std::endl;
    }

    virtual bool init_components() = 0;
    virtual void deinit_components() = 0;

    bool is_connected() {
        static int value = 4;
        std::cout << "is_connected" << std::endl;
        value--;
        return value >= 0;
    }

    void execute() {
        std::cout << "execute" << std::endl;
    }
};

class MicrorosReal : public Microros {
private:

    bool init_components() override {
        std::cout << "init_components" << std::endl;
        return true;
    }
    
    void deinit_components() override {
        std::cout << "deinit_components" << std::endl;
    }
};

struct A {
    A(int i) : i{i} {}
    friend std::ostream& operator<<(std::ostream&, A const &);
private:
    int i;
};

std::ostream& operator<<(std::ostream& os, A const & a) {
    os << a.i;
    return os;
}

template<typename T>
void set_t(T t) {
    auto static static_t = t;
    static_t = t;
    std::cout << static_t << std::endl;
}

int main(int argc, char const *argv[]) {

    auto micro_ros = MicrorosReal{};
    // micro_ros.run();
    set_t(1);
    set_t(3);

    set_t(A{4});
    set_t(A{3});
    return EXIT_SUCCESS;
}
