#pragma once
#include<vector>
#include<mutex>
#include<cstdint>
#include<algorithm>

struct TimerNode
{
    int fd;
    uint64_t expireTime;
};
class MinHeapTimer
{
    public:
    MinHeapTimer()
      {
         for(int i=0;i<65536;i++)
         {
            index_map[i]=-1;
         }
      }
       void add(int _fd,uint64_t _expireTime)
       {
              if (_fd < 0 || _fd >= 65536) return;
              std::lock_guard<std::mutex> lock(mtx);
              if (index_map[_fd] != -1) return;
              struct TimerNode node;
              node.fd= _fd;
              node.expireTime=_expireTime;
              heap.push_back(node);
              index_map[_fd] = heap.size()-1;
              adjustup(heap.size()-1);
       }
           void refresh(int _fd, uint64_t _expireTime)
       {
             if (_fd < 0 || _fd >= 65536) return;
             std::lock_guard<std::mutex> lock(mtx);
            int index=index_map[_fd];
            if(index==-1)
            {
                return;
            }
             if(heap[index].expireTime==_expireTime)
             {
                return;
             }
             else if(heap[index].expireTime<_expireTime)
             {
                 heap[index].expireTime=_expireTime;
                 adjustdown(index);
             }else
             {
                 heap[index].expireTime=_expireTime;
                 adjustup(index);
             }
       }
       bool next_expire(uint64_t& out)
       {
          std::lock_guard<std::mutex> lock(mtx);
          if(heap.empty())
          {
            return false;
          }
          out=heap[0].expireTime;
          return true;
       }
       bool pop_if_expired(uint64_t now, TimerNode& out)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (heap.empty()) return false;
    if (heap[0].expireTime > now) return false;

    out = heap[0];
    pop_unlocked();
    return true;
}
       void remove(int _fd)
       {
             if (_fd < 0 || _fd >= 65536) return;
           std::lock_guard<std::mutex> lock(mtx);
           int index=index_map[_fd];
           if(index==-1)
           {
               return;
           }
           if(index==heap.size()-1)
           {
               index_map[_fd]=-1;
               heap.pop_back();
               return;
           }
           swap_node(index,heap.size()-1);
           index_map[_fd]=-1;
           heap.pop_back();
           int parent = (index - 1) / 2;
          if (index > 0 && heap[index].expireTime < heap[parent].expireTime)
               adjustup(index);
          else
               adjustdown(index);
       }
       bool empty()
       {
           std::lock_guard<std::mutex> lock(mtx);
           return heap.empty();
       }
       private:
         void pop_unlocked()
       {
            if(heap.size()==0)
            {
                return;
            }
            int removed_fd = heap[0].fd;
            swap_node(0,heap.size()-1);
            index_map[removed_fd]=-1;
            heap.pop_back();
            if(!heap.empty())
            adjustdown(0);
       }

       void swap_node(int i, int j)
    {
        std::swap(heap[i], heap[j]);
        index_map[heap[i].fd] = i;
        index_map[heap[j].fd] = j;
    }

      void adjustup(int index)
      {
           while(index>0)
           {
                int parent=(index-1)/2;
                if(heap[parent].expireTime<=heap[index].expireTime)
                {
                    break;
                }
                 swap_node(index,parent);
                index=parent;
           }
      }
      void adjustdown(int index)
      {
           while(true)
           {
                int leftchild=index*2+1;
                if(leftchild>=heap.size())
                {
                    break;
                }
                int minchild=leftchild;
                if(leftchild+1<heap.size()&&heap[leftchild+1].expireTime<heap[leftchild].expireTime)
                {
                    minchild=leftchild+1;
                }
                if(heap[index].expireTime>heap[minchild].expireTime)
                {
                      swap_node(index,minchild);
                }else
                {
                    break;
                }
                index=minchild;
           }
      }
    std::vector<TimerNode> heap;
    int index_map[65536];
    std::mutex mtx;
};
