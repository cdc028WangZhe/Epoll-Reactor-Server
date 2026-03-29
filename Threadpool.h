#pragma once
#include<pthread.h>
#include<semaphore.h>
#include<string>
#include<vector>
#include<sys/types.h>
#include"Connection.hpp"
#include<functional>
const int max_queue_size= 10000;
const int max_thread_num= 10;
using func_t=std::function<void()>;
class threadpool
{
public:

    static threadpool& getinstance()
    {

        static threadpool instance;
        return instance;
    }
    void start()
    {

        
        for (int i = 0; i < max_thread_num; i++)
        {

            pthread_t tid;
            pthread_create(&tid, NULL, handlertask, this);
            pthread_detach(tid);
        }
    }


    func_t pop()
    {  
        sem_wait(&element);  
        pthread_mutex_lock(&consumer_mutex); 
        func_t data = std::move(q[c_index]);  
        c_index = (c_index + 1) % Max_task_size; 
        pthread_mutex_unlock(&consumer_mutex); 
        sem_post(&space);  
        return data; 
    }
    
    void push(const func_t& T)
    {
        sem_wait(&space);  
        pthread_mutex_lock(&producer_mutex);
        q[p_index] = T;    
        p_index = (p_index + 1) % Max_task_size;
        pthread_mutex_unlock(&producer_mutex);  
        sem_post(&element);  
    }

    ~threadpool()
    {
        pthread_mutex_destroy(&consumer_mutex);
        pthread_mutex_destroy(&producer_mutex);
        sem_destroy(&element);
        sem_destroy(&space);
    }
    threadpool(const threadpool&) = delete;
    threadpool& operator=(const threadpool&) = delete;
private:
   
    threadpool(int max_num = max_thread_num, int max_task_size = max_queue_size)
        :Max_size(max_num)       
        , c_index(0)            
        , p_index(0)             
        , Max_task_size(max_task_size) 
    {
        q.resize(Max_task_size); 
        pthread_mutex_init(&consumer_mutex, NULL);
        pthread_mutex_init(&producer_mutex,NULL);
        sem_init(&element, 0, 0);
        sem_init(&space, 0, Max_task_size);
    }

   
    static void* handlertask(void* args)
    {
        
        threadpool* tp = (threadpool*)args;
        while (1)
        {

            func_t task = tp->pop();
            task();
        }
        return NULL;
    }

    std::vector<func_t> q;
    int Max_size;
    pthread_mutex_t consumer_mutex;
    pthread_mutex_t producer_mutex;
    int Max_task_size;
    int c_index;
    int p_index;
    sem_t element;
    sem_t space;
};

