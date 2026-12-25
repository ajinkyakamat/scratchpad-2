#include <algorithm>
#include <cstdlib>
#include <span>
#include <vector>
#include <iostream>
#include <functional>

typedef void (*TaskFunction)(void*);
void * g_task_object;
TaskFunction g_task_function;

void delete_task(int) {

}

template<typename Callable>
class Task {
public:

    Task(Callable && callable) : m_callable{std::forward<Callable>(callable)} {
        g_task_object = this;
        g_task_function = &Task::run;
    }

private:

    static void run(void * obj) {
        auto& self = *std::launder(reinterpret_cast<Task*>(obj));
        std::invoke(self.m_callable);
        self.m_task_handle = 0;
        delete_task(self.m_task_handle);
    }

    int m_task_handle;
    Callable m_callable;

};


int main(int argc, char const *argv[]) {

    int i = 301343;
    auto task = Task{[&](){
        std::cout << i << std::endl;
    }};

    g_task_function(g_task_object);

    
    return EXIT_SUCCESS;
}
