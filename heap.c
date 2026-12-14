//
// Created by Drags on 16.11.2021.
//

#include "heap.h"
#define PAGE 4096

struct memory_manager_t memory_manager;

int heap_setup(void)
{
    if(memory_manager.init==1) return -1;
    void* tmp= custom_sbrk(0);
    if(tmp==NULL) return -1;
    memory_manager.init=1;
    memory_manager.memory_start=tmp;
    memory_manager.memory_size=0;
    memory_manager.first_memory_chunk=NULL;
    return 0;
}
void heap_clean(void)
{
    custom_sbrk(-(long)memory_manager.memory_size);
    memory_manager.init=0;
    memory_manager.first_memory_chunk=NULL;
    memory_manager.memory_size=0;
    memory_manager.memory_start=NULL;
}

void count_sum(struct memory_chunk_t* chunk){
    int sum=0;
    union ptr_sum ptr;
    if(chunk->next!=NULL)
    {
        ptr.ptr=chunk->next;
        for(int i=0; i<8; i++)
            sum+=ptr.byte[i];
    }

    if(chunk->prev!=NULL)
    {
        ptr.ptr=chunk->prev;
        for(int i=0; i<8; i++)
            sum+=ptr.byte[i];
    }

    sum+=(int)chunk->size;
    sum+=(int)chunk->free;
    chunk->checksum=sum;
}
int check_sum(struct memory_chunk_t* chunk){
    int sum=0;
    union ptr_sum ptr;
    if(chunk->next!=NULL)
    {
        ptr.ptr=chunk->next;
        for(int i=0; i<8; i++)
            sum+=ptr.byte[i];
    }

    if(chunk->prev!=NULL)
    {
        ptr.ptr=chunk->prev;
        for(int i=0; i<8; i++)
            sum+=ptr.byte[i];
    }

    if(chunk->size<=0 || chunk->size>2147483647) return 1;
    sum+=(int)chunk->size;

    sum+=(int)chunk->free;
    if((int)chunk->checksum==(int)sum) return 0;
    return 1;
}

int heap_validate(void)
{
    if(memory_manager.init==0) return 2;
    if(memory_manager.first_memory_chunk==NULL) return 0;

    struct memory_chunk_t* memchunk=memory_manager.first_memory_chunk;

    while(memchunk)
    {
        if(check_sum(memchunk)!=0) return 3;
        if(memchunk->free==0)
        {
            for(int i=0; i<FENCE; i++)
            {
                char tmp=*((char*)memchunk + sizeof(struct memory_chunk_t)+i);
                if(tmp!='#') return 1;
                tmp=*((char*)memchunk+sizeof(struct memory_chunk_t)+memchunk->size+i+FENCE);
                if(tmp!='#') return 1;
            }
        }
        memchunk=memchunk->next;
    }
    return 0;
}

void  heap_free(void* memblock)
{
    if(memblock==NULL) return;
    struct memory_chunk_t* currmemchunk = (struct memory_chunk_t*)((char*)memblock-sizeof (struct memory_chunk_t)-FENCE);

    struct memory_chunk_t* ptr=memory_manager.first_memory_chunk;
    int flg=0;
    while(ptr)
    {
        if(ptr==currmemchunk)
        {
            flg=1;
            break;
        }
        ptr=ptr->next;
    }
    if(flg==0) return;

    currmemchunk->free=1;
    count_sum(currmemchunk);

    if(currmemchunk->next)
    {
        int tmp3=(int)((char*)currmemchunk->next-((char*)currmemchunk+ (int)sizeof(struct memory_chunk_t)));
        currmemchunk->size=tmp3;
        count_sum(currmemchunk);

        if(currmemchunk->next->free==1)
        {
            currmemchunk->size=(int)(((char*)currmemchunk->next->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t))));
            currmemchunk->next=currmemchunk->next->next;
            currmemchunk->next->prev=currmemchunk;

            currmemchunk->free=1;

            count_sum(currmemchunk);
            count_sum(currmemchunk->next);
        }
    }

    if(currmemchunk->prev && currmemchunk->prev->free==1)
    {
        struct memory_chunk_t* prevchunk = currmemchunk->prev;
        prevchunk->size=(int)(((char*)prevchunk->next-((char*)prevchunk+ sizeof(struct memory_chunk_t))));
        prevchunk->size=currmemchunk->size+prevchunk->size+sizeof(struct memory_chunk_t);
        prevchunk->next=currmemchunk->next;

        if(currmemchunk->next)
        {
            currmemchunk->next->prev=prevchunk;
            count_sum(currmemchunk->next);
        }

        currmemchunk=prevchunk;
        currmemchunk->free=1;
        count_sum(currmemchunk);
    }

    //&& currmemchunk->prev!=NULL
    if(currmemchunk->next==NULL && currmemchunk->prev!=NULL)
    {

        currmemchunk->size+=2*FENCE;
        struct memory_chunk_t* prevchunk=currmemchunk->prev;
        int to_free= (char*)custom_sbrk(0)-((char*)currmemchunk->prev+ sizeof(struct memory_chunk_t)+currmemchunk->prev->size+2*FENCE);
        memory_manager.memory_size-=to_free;
        custom_sbrk(-to_free);
        prevchunk->next=NULL;
        count_sum(prevchunk);
    }

    if(currmemchunk->next==NULL && currmemchunk->prev==NULL)
    {
        int to_free= (char*)custom_sbrk(0)-(char*)currmemchunk;
        memory_manager.memory_size-=to_free;
        custom_sbrk(-to_free);
        memory_manager.first_memory_chunk=NULL;
    }
}

void* heap_malloc(size_t size)
{
    if((int)size<=0) return NULL;
    if (size > 65057756) return NULL;
    long total_size=(long)(2*FENCE+size+sizeof(struct memory_chunk_t));

    if(memory_manager.first_memory_chunk==NULL)
    {
        void* tmp= custom_sbrk(total_size);
        if(tmp==NULL) return NULL;
        memory_manager.memory_size+=total_size;

        memory_manager.first_memory_chunk=(struct memory_chunk_t*)memory_manager.memory_start;

        memory_manager.first_memory_chunk->prev=NULL;
        memory_manager.first_memory_chunk->next=NULL;
        memory_manager.first_memory_chunk->size=size;
        memory_manager.first_memory_chunk->free=0;

        for(int i=0; i<FENCE; i++)
        {
            *((char*)memory_manager.first_memory_chunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)memory_manager.first_memory_chunk + (int)size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
        }

        count_sum(memory_manager.first_memory_chunk);
        return ((char*)memory_manager.first_memory_chunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    struct memory_chunk_t* currmemchunk=memory_manager.first_memory_chunk;

    while(currmemchunk)
    {
        if(currmemchunk->free==1 && currmemchunk->size>=size+2*FENCE)
        {
            currmemchunk->size=size;
            currmemchunk->free=0;
            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
            }
            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t)+FENCE);
        }
        if(!currmemchunk->next) break;
        currmemchunk=currmemchunk->next;
    }

    void* tmp= custom_sbrk(total_size);
    if(tmp==NULL) return NULL;
    memory_manager.memory_size+=total_size;

    struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)currmemchunk + sizeof ( struct memory_chunk_t) + currmemchunk->size + 2*FENCE);

    newmemchunk->size=size;
    newmemchunk->prev=currmemchunk;
    count_sum(newmemchunk->prev);
    newmemchunk->next=NULL;
    newmemchunk->free=0;

    currmemchunk->next=newmemchunk;

    for(int i=0; i<FENCE; i++)
    {
        *((char*)newmemchunk + sizeof(struct memory_chunk_t)+i)='#';
        *((char*)newmemchunk + (int)size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
    }

    count_sum(currmemchunk);
    count_sum(newmemchunk);
    return ((char*)newmemchunk + sizeof(struct memory_chunk_t) + FENCE);
}
void* heap_calloc(size_t number, size_t size)
{
    void* ptr = heap_malloc(size*number);
    if(ptr==NULL) return NULL;
    memset(ptr,0,(size*number));
    return ptr;
}
void* heap_realloc(void* memblock, size_t size)
{
    if(memory_manager.init==0 || (int)size<0 || size > 65057756) return NULL;

    if(size==0) {
        heap_free((char*)memblock);
        return NULL;
    }

    if(memblock==NULL)
    {
        void* newblock=heap_malloc((int)size);
        return newblock;
    }

    if(get_pointer_type(memblock)!=pointer_valid) return NULL;
    struct memory_chunk_t* currmemchunk=(struct memory_chunk_t*)((char*)memblock-sizeof(struct memory_chunk_t)-FENCE);

    //
    // Zmiana rozmiaru bloku w miejscu
    if(currmemchunk->next && currmemchunk->next->free==0)
    {
        if((int)((char*)currmemchunk->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            currmemchunk->size=size;
            currmemchunk->free=0;

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }
            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
    }
    //zmniejszenie bloku danych zwiekszeqnie bloku free!
    if(currmemchunk->next && currmemchunk->next->free==1)
    {
        if((int)((char*)currmemchunk->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            currmemchunk->size=size;
            currmemchunk->free=0;

            //TEST-BEG PRZESUNIECIE BLOKU FREE I ZWIEKSZENIE SIZE
            void* new_next=currmemchunk->next->next;
            void* new_prev=currmemchunk->next->prev;

            struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)currmemchunk + sizeof ( struct memory_chunk_t) + currmemchunk->size + 2*FENCE);

            newmemchunk->next=new_next;
            newmemchunk->prev=new_prev;
            newmemchunk->free=1;

            ((struct memory_chunk_t*)((char*)new_next))->prev=newmemchunk;
            count_sum(((struct memory_chunk_t*)((char*)new_next)));

            currmemchunk->next=newmemchunk;
            count_sum(currmemchunk);

            int new_size=(int)((char*)currmemchunk->next->next-((char*)currmemchunk->next+ sizeof(struct memory_chunk_t)));
            newmemchunk->size=new_size;
            count_sum(newmemchunk);
            //TEST-END

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }

            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
        if((int)((char*)currmemchunk->next->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            void* new_next=currmemchunk->next->next;
            void* new_prev=currmemchunk->next->prev;

            if((int)((char*)currmemchunk->next->next-(((char*)currmemchunk + sizeof ( struct memory_chunk_t) + size + 2*FENCE))>(int)sizeof(struct memory_chunk_t)))
            {
                struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)currmemchunk + sizeof ( struct memory_chunk_t) + size + 2*FENCE);

                newmemchunk->next=new_next;
                newmemchunk->prev=new_prev;
                newmemchunk->free=1;
                int new_size=(int)((char*)newmemchunk->next-((char*)newmemchunk+ sizeof(struct memory_chunk_t)));
                newmemchunk->size=new_size;
                count_sum(newmemchunk);

                ((struct memory_chunk_t*)((char*)new_next))->prev=newmemchunk;
                count_sum(((struct memory_chunk_t*)((char*)new_next)));

                currmemchunk->next=newmemchunk;
                currmemchunk->size=size;
                currmemchunk->free=0;
                count_sum(currmemchunk);
                check_sum(newmemchunk);
            }
            else
            {
                currmemchunk->next=currmemchunk->next->next;
                currmemchunk->next->prev=currmemchunk;
                count_sum(currmemchunk->next);

                currmemchunk->size=size;
                currmemchunk->free=0;

                count_sum(currmemchunk);
            }

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }

            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
    }

    if((int)currmemchunk->size>(int)(size) && currmemchunk->next==NULL)
    {
        int to_free=currmemchunk->size-size;
        custom_sbrk(-to_free);
        memory_manager.memory_size-=to_free;

        currmemchunk->size=size;
        currmemchunk->free=0;

        for(int i=0; i<FENCE; i++)
        {
            *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
        }
        count_sum(currmemchunk);
        return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    if((int)currmemchunk->size==(int)size) return memblock;

    //
    // Zwiększenie ostatniego bloku
    if(currmemchunk->next==NULL && currmemchunk->size<size)
    {
        int ask_os =(int)(((char*)currmemchunk+(int)sizeof(struct memory_chunk_t)+size+2*FENCE) - ((char*)currmemchunk+(int)sizeof(struct memory_chunk_t)+currmemchunk->size+2*FENCE));
        void* tmp= custom_sbrk(ask_os);
        if(tmp==NULL) return NULL;
        memory_manager.memory_size+=ask_os;

        currmemchunk->size=size;
        currmemchunk->free=0;

        for(int i=0; i<FENCE; i++)
        {
            *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
        }
        count_sum(currmemchunk);
        return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    void* new = heap_malloc(size);
    if(new==NULL) return NULL;

    memmove(new,(char*)currmemchunk+FENCE+sizeof(struct memory_chunk_t),(int)((struct memory_chunk_t*)currmemchunk)->size);
    heap_free(((char*)currmemchunk+FENCE+sizeof(struct memory_chunk_t)));

    count_sum((struct memory_chunk_t*)((char*)new-FENCE- sizeof(struct memory_chunk_t)));
    return new;
}

void* heap_malloc_aligned(size_t size)
{
    //if(heap_validate()!=0) return NULL;
    if((int)size<=0) return NULL;
    if (size > 65057756) return NULL;

    char* ptr=(char*)memory_manager.memory_start;

    if(memory_manager.first_memory_chunk==NULL)
    {
        while (((intptr_t)ptr & (intptr_t)(PAGE - 1)) != 0) ptr++;
        ptr+=PAGE;

        long total_size=(long)((char*)ptr+FENCE+size-(char*)memory_manager.memory_start);
        void* tmp= custom_sbrk(total_size);
        if(tmp==NULL) return NULL;
        memory_manager.memory_size+=total_size;

        memory_manager.first_memory_chunk=(struct memory_chunk_t*)memory_manager.memory_start;

        memory_manager.first_memory_chunk->prev=NULL;
        memory_manager.first_memory_chunk->next=NULL;
        memory_manager.first_memory_chunk->size=total_size-2*sizeof(struct memory_chunk_t)-2*FENCE-size;
        memory_manager.first_memory_chunk->free=1;

        struct memory_chunk_t* currmemchunk=(struct memory_chunk_t*)((char*)ptr-FENCE-sizeof(struct memory_chunk_t));
        currmemchunk->next=NULL;
        currmemchunk->prev=memory_manager.first_memory_chunk;
        currmemchunk->free=0;
        currmemchunk->size=size;

        memory_manager.first_memory_chunk->next=currmemchunk;

        count_sum(currmemchunk);
        count_sum(memory_manager.first_memory_chunk);

        for(int i=0; i<FENCE; i++)
        {
            *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)currmemchunk + (int)currmemchunk->size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
        }
        if(heap_validate()!=0) printf("FIRST BLOCK ERROR: %d",heap_validate());
        return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    struct memory_chunk_t* currmemchunk=memory_manager.first_memory_chunk;

    while (((intptr_t)ptr & (intptr_t)(PAGE - 1)) != 0) ptr++;
    ptr+=PAGE;

    while (currmemchunk->next!=NULL)
    {
        while ((char*) currmemchunk->next <= (char*) ptr - sizeof(struct memory_chunk_t) - FENCE)
        {
            if (currmemchunk->next==NULL) break;//jesli wywala to znaczy że nie ma kolejnego chunka (poza alokowana pamiecia?)
            currmemchunk=currmemchunk->next;
        }
        if (currmemchunk->free == 1 && (char*)ptr + size + FENCE < (char*) currmemchunk->next) break;
        ptr += PAGE;
    }

    //Pierwszy jest wolny
    if(currmemchunk->prev==NULL)
    {
        void* nextchunk=(char*)currmemchunk->next;

        struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)ptr-FENCE-sizeof(struct memory_chunk_t));
        newmemchunk->size=size;
        newmemchunk->prev=NULL;
        newmemchunk->next=NULL;
        newmemchunk->free=0;

        //Jeśli zmieści się WOLNY blok PRZED aligned:
        if(((char*)newmemchunk-(char*)currmemchunk)>(long)sizeof(struct memory_chunk_t))
        {
            currmemchunk->free=1;
            currmemchunk->next=newmemchunk;
            newmemchunk->prev=currmemchunk;
            currmemchunk->size=(char*)newmemchunk-((char*)currmemchunk+sizeof (struct memory_chunk_t));

            count_sum(currmemchunk);
            count_sum(newmemchunk);
        }
        else
        {
            newmemchunk->next=nextchunk;
            memory_manager.first_memory_chunk=newmemchunk;

            count_sum(newmemchunk);
            count_sum(memory_manager.first_memory_chunk);
        }

        //Jeśli zmieści się WOLNY blok ZA aligned:
        //[curr    new     free   next
        //[SFfffff S#|Uuu# SFffff S#|Uuuuuuuu#]

        if((char*)nextchunk-((char*)newmemchunk+newmemchunk->size+2*FENCE+ sizeof(struct memory_chunk_t))>(long)sizeof(struct memory_chunk_t))
        {
            struct memory_chunk_t* freechunk=(struct memory_chunk_t*)((char*)newmemchunk+ sizeof(struct memory_chunk_t)+2*FENCE);
            freechunk->next=nextchunk;
            freechunk->prev=newmemchunk;
            newmemchunk->next=freechunk;
            count_sum(newmemchunk);
            freechunk->size=(char*)nextchunk-((char*)freechunk+ sizeof(struct memory_chunk_t));
            freechunk->free=1;
            count_sum(freechunk);

            ((struct memory_chunk_t*)((char*)nextchunk))->prev=freechunk;
            count_sum(((struct memory_chunk_t*)((char*)nextchunk)));
        }
        else
        {
            newmemchunk->next=nextchunk;
            count_sum(newmemchunk);
            ((struct memory_chunk_t*)((char*)nextchunk))->prev=newmemchunk;
            count_sum(((struct memory_chunk_t*)((char*)nextchunk)));
        }

        for(int i=0; i<FENCE; i++)
        {
            *((char*)newmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)newmemchunk + (int)newmemchunk->size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
        }

        count_sum(newmemchunk);
        if(heap_validate()!=0) puts("FIRST FREE BLOCK ERROR\n");
        return ((char*)newmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    //tworzenie nowego bloku za ostatnim - custom_sbrk()
    if(!currmemchunk->next)
    {
        if((char*)ptr<(char*)currmemchunk+ 2*sizeof(struct memory_chunk_t)+3*FENCE+currmemchunk->size)
        {
            while((char*)ptr<(char*)currmemchunk+ 2*sizeof(struct memory_chunk_t)+3*FENCE+currmemchunk->size) ptr+=PAGE;
        }

        unsigned long to_allocate=((char*)ptr+size+FENCE)-(char*)custom_sbrk(0);
        void*tmp=custom_sbrk(to_allocate);
        if(tmp==NULL) return NULL;
        memory_manager.memory_size+=to_allocate;

        struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)ptr-FENCE-sizeof(struct memory_chunk_t));

        //int tmp_SIZE_CHECK=(((char*)newmemchunk)-((char*)currmemchunk+ sizeof(struct memory_chunk_t)+2*FENCE+currmemchunk->size));
        //printf("%d",tmp_SIZE_CHECK);

        if((((char*)newmemchunk)-((char*)currmemchunk+ sizeof(struct memory_chunk_t)+2*FENCE+currmemchunk->size))>(long)sizeof(struct memory_chunk_t))
        {
            struct memory_chunk_t* freememchunk=(struct memory_chunk_t*)((char*)currmemchunk+ sizeof(struct memory_chunk_t)+2*FENCE+currmemchunk->size);
            freememchunk->prev=currmemchunk;
            freememchunk->next=newmemchunk;
            freememchunk->size=(char*)newmemchunk-((char*)freememchunk + sizeof(struct memory_chunk_t));
            freememchunk->free=1;
            count_sum(freememchunk);

            newmemchunk->prev=freememchunk;
            count_sum(newmemchunk);

            currmemchunk->next=freememchunk;
            count_sum(currmemchunk);
        }
        else
        {
            currmemchunk->next=newmemchunk;
            count_sum(currmemchunk);

            newmemchunk->prev=currmemchunk;
            count_sum(newmemchunk);
        }

        newmemchunk->size=size;
        newmemchunk->free=0;
        newmemchunk->next=NULL;
        count_sum(newmemchunk);

        for(int i=0; i<FENCE; i++)
        {
            *((char*)newmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)newmemchunk + newmemchunk->size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
        }

        if(heap_validate()!=0) printf("NEWBLOCK ERROR: %d\n",heap_validate());

        return ((char*)newmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    //standard procedure wpychamy nowy blok miedzy istniejace pierwszy aligned!
    // USED     -    FREE     -    USED //
    // USED - FREE - USED - FREE - USED //

    struct memory_chunk_t tmp_chunk;
    tmp_chunk.prev=currmemchunk->prev;
    tmp_chunk.next=currmemchunk->next;
    tmp_chunk.size=currmemchunk->size;

    struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)ptr-FENCE-sizeof(struct memory_chunk_t));

    //Jeśli zmieści się WOLNY blok PRZED aligned:
    //int new_size_tmp=(int)(((char*)newmemchunk+sizeof (struct memory_chunk_t))-((char*)prevchunk+chunksize+2*FENCE+ sizeof(struct memory_chunk_t)));
    //printf("1. %d\n",new_size_tmp);
    if((((char*)newmemchunk)-((char*)tmp_chunk.prev+tmp_chunk.prev->size+2*FENCE+ sizeof(struct memory_chunk_t)))>(long)sizeof(struct memory_chunk_t))
    {

        struct memory_chunk_t* front_freememchunk=(struct memory_chunk_t*)((char*)tmp_chunk.prev+ sizeof(struct memory_chunk_t)+2*FENCE+tmp_chunk.prev->size);
        front_freememchunk->prev=tmp_chunk.prev;
        front_freememchunk->next=newmemchunk;
        front_freememchunk->size=(char*)newmemchunk-((char*)front_freememchunk + sizeof(struct memory_chunk_t));
        front_freememchunk->free=1;
        count_sum(front_freememchunk);

        newmemchunk->prev=front_freememchunk;
        count_sum(newmemchunk);

        tmp_chunk.prev->next=front_freememchunk;
        count_sum(tmp_chunk.prev);
    }
    else
    {
        tmp_chunk.prev->next=newmemchunk;
        count_sum(tmp_chunk.prev->next);

        newmemchunk->prev=tmp_chunk.prev;
        count_sum(newmemchunk);
    }

    //Jeśli zmieści się WOLNY blok ZA aligned:
    //new_size_tmp=(int)((char*)nextchunk-((char*)newmemchunk+newmemchunk->size+2*FENCE+ sizeof(struct memory_chunk_t)));
    //printf("2. %d\n",new_size_tmp);

    if((char*)tmp_chunk.next-((char*)newmemchunk+size+2*FENCE+ sizeof(struct memory_chunk_t))>(long)sizeof(struct memory_chunk_t))
    {
        struct memory_chunk_t* back_freememchunk=(struct memory_chunk_t*)((char*)newmemchunk+size + sizeof(struct memory_chunk_t)+2*FENCE);

        back_freememchunk->prev=newmemchunk;
        back_freememchunk->next=tmp_chunk.next;
        back_freememchunk->size=(char*)tmp_chunk.next-((char*)back_freememchunk + sizeof(struct memory_chunk_t));
        back_freememchunk->free=1;
        count_sum(back_freememchunk);

        newmemchunk->next=back_freememchunk;
        count_sum(newmemchunk);

        tmp_chunk.next->prev=back_freememchunk;
        count_sum(tmp_chunk.next);
    }
    else
    {
        newmemchunk->next=tmp_chunk.next;
        tmp_chunk.next->prev=newmemchunk;
        count_sum(tmp_chunk.next);
        count_sum(newmemchunk);
    }

    newmemchunk->size=size;
    newmemchunk->free=0;
    count_sum(newmemchunk);
    count_sum(newmemchunk->next);
    count_sum(newmemchunk->prev);

    for(int i=0; i<FENCE; i++)
    {
        *((char*)newmemchunk + sizeof(struct memory_chunk_t)+i)='#';
        *((char*)newmemchunk + (int)newmemchunk->size + FENCE +sizeof(struct memory_chunk_t)+i)='#';
    }

    if(heap_validate()!=0) printf("STANDARD FREE BLOCK ERROR: %d\n",heap_validate());
    return ((char*)newmemchunk + sizeof(struct memory_chunk_t) + FENCE);
}

void* heap_calloc_aligned(size_t number, size_t size)
{
    void* ptr = heap_malloc_aligned(size*number);
    if(ptr==NULL) return NULL;
    memset(ptr,0,(size*number));
    return ptr;
}
void* heap_realloc_aligned(void* memblock, size_t size)
{
    if(memory_manager.init==0 || (int)size<0 || size > 65057756) return NULL;

    if(size==0) {
        heap_free((char*)memblock);
        return NULL;
    }

    if(memblock==NULL)
    {
        void* newblock=heap_malloc_aligned((int)size);
        return newblock;
    }

    if(get_pointer_type(memblock)!=pointer_valid) return NULL;
    struct memory_chunk_t* currmemchunk=(struct memory_chunk_t*)((char*)memblock-sizeof(struct memory_chunk_t)-FENCE);

    //
    // Zmiana rozmiaru bloku w miejscu
    if(currmemchunk->next && currmemchunk->next->free==0)
    {
        if((int)((char*)currmemchunk->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            currmemchunk->size=size;
            currmemchunk->free=0;

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }
            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
    }
    //zmniejszenie bloku danych zwiekszeqnie bloku free!
    if(currmemchunk->next && currmemchunk->next->free==1)
    {
        if((int)((char*)currmemchunk->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            currmemchunk->size=size;
            currmemchunk->free=0;

            //TEST-BEG PRZESUNIECIE BLOKU FREE I ZWIEKSZENIE SIZE
            void* new_next=currmemchunk->next->next;
            void* new_prev=currmemchunk->next->prev;

            struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)currmemchunk + sizeof ( struct memory_chunk_t) + currmemchunk->size + 2*FENCE);

            newmemchunk->next=new_next;
            newmemchunk->prev=new_prev;
            newmemchunk->free=1;

            ((struct memory_chunk_t*)((char*)new_next))->prev=newmemchunk;
            count_sum(((struct memory_chunk_t*)((char*)new_next)));

            currmemchunk->next=newmemchunk;
            count_sum(currmemchunk);

            int new_size=(int)((char*)currmemchunk->next->next-((char*)currmemchunk->next+ sizeof(struct memory_chunk_t)));
            newmemchunk->size=new_size;
            count_sum(newmemchunk);
            //TEST-END

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }

            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
        if((int)((char*)currmemchunk->next->next-((char*)currmemchunk+ sizeof(struct memory_chunk_t)))>(int)(size+2*FENCE))
        {
            void* new_next=currmemchunk->next->next;
            void* new_prev=currmemchunk->next->prev;

            if((int)((char*)currmemchunk->next->next-(((char*)currmemchunk + sizeof ( struct memory_chunk_t) + size + 2*FENCE))>(int)sizeof(struct memory_chunk_t)))
            {
                struct memory_chunk_t* newmemchunk=(struct memory_chunk_t*)((char*)currmemchunk + sizeof ( struct memory_chunk_t) + size + 2*FENCE);

                newmemchunk->next=new_next;
                newmemchunk->prev=new_prev;
                newmemchunk->free=1;
                int new_size=(int)((char*)newmemchunk->next-((char*)newmemchunk+ sizeof(struct memory_chunk_t)));
                newmemchunk->size=new_size;
                count_sum(newmemchunk);

                ((struct memory_chunk_t*)((char*)new_next))->prev=newmemchunk;
                count_sum(((struct memory_chunk_t*)((char*)new_next)));

                currmemchunk->next=newmemchunk;
                currmemchunk->size=size;
                currmemchunk->free=0;
                count_sum(currmemchunk);
                check_sum(newmemchunk);
            }
            else
            {
                currmemchunk->next=currmemchunk->next->next;
                currmemchunk->next->prev=currmemchunk;
                count_sum(currmemchunk->next);

                currmemchunk->size=size;
                currmemchunk->free=0;

                count_sum(currmemchunk);
            }

            for(int i=0; i<FENCE; i++)
            {
                *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
                *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
            }

            count_sum(currmemchunk);
            return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
        }
    }

    if((int)currmemchunk->size>(int)(size) && currmemchunk->next==NULL)
    {
        int to_free=currmemchunk->size-size;
        custom_sbrk(-to_free);
        memory_manager.memory_size-=to_free;

        currmemchunk->size=size;
        currmemchunk->free=0;

        for(int i=0; i<FENCE; i++)
        {
            *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
        }
        count_sum(currmemchunk);
        return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    if((int)currmemchunk->size==(int)size) return memblock;

    //
    // Zwiększenie ostatniego bloku
    if(currmemchunk->next==NULL && currmemchunk->size<size)
    {
        int ask_os =(int)(((char*)currmemchunk+(int)sizeof(struct memory_chunk_t)+size+2*FENCE) - ((char*)currmemchunk+(int)sizeof(struct memory_chunk_t)+currmemchunk->size+2*FENCE));
        void* tmp= custom_sbrk(ask_os);
        if(tmp==NULL) return NULL;
        memory_manager.memory_size+=ask_os;

        currmemchunk->size=size;
        currmemchunk->free=0;

        for(int i=0; i<FENCE; i++)
        {
            *((char*)currmemchunk + sizeof(struct memory_chunk_t)+i)='#';
            *((char*)currmemchunk + (int)size + FENCE + sizeof(struct memory_chunk_t)+i)='#';
        }
        count_sum(currmemchunk);
        return ((char*)currmemchunk + sizeof(struct memory_chunk_t) + FENCE);
    }

    void* new = heap_malloc_aligned(size);
    if(new==NULL) return NULL;

    memmove(new,(char*)currmemchunk+FENCE+sizeof(struct memory_chunk_t),(int)((struct memory_chunk_t*)currmemchunk)->size);
    heap_free(((char*)currmemchunk+FENCE+sizeof(struct memory_chunk_t)));

    count_sum((struct memory_chunk_t*)((char*)new-FENCE- sizeof(struct memory_chunk_t)));
    return new;
}

enum pointer_type_t get_pointer_type(const void* const pointer)
        {
    if(pointer==NULL) return pointer_null;
    if(memory_manager.first_memory_chunk==NULL || memory_manager.init==0) return pointer_unallocated;

    struct memory_chunk_t* memchunk=memory_manager.first_memory_chunk;

    while((char*)memchunk->next<=(char*)pointer && memchunk->next)
        memchunk=memchunk->next;

    if((char*)pointer>((char*)memory_manager.memory_start+memory_manager.memory_size)) return pointer_unallocated;
    if((char*)pointer==((char*)memchunk+(int)sizeof(struct memory_chunk_t)+FENCE) && memchunk->free==0) return pointer_valid;
    if((char*)pointer>=((char*)memchunk) && (char*)pointer<((char*)memchunk+(int)sizeof(struct memory_chunk_t)+memchunk->size+2*FENCE) && memchunk->free==1) return pointer_unallocated;
    if((char*)pointer>=((char*)memchunk+(int)sizeof(struct memory_chunk_t)+memchunk->size+2*FENCE) && (char*)pointer<(char*)memchunk->next) return pointer_unallocated;
    if(((char*)pointer>=(char*)memchunk) && ((char*)pointer<((char*)memchunk+(int)sizeof(struct memory_chunk_t)))) return pointer_control_block;
    if((char*)pointer>=((char*)memchunk + sizeof(struct memory_chunk_t)) && (char*)pointer<((char*)memchunk + sizeof(struct memory_chunk_t)+FENCE)) return pointer_inside_fences; //FRONT
    if(((char*)pointer>=((char*)memchunk+(int)sizeof(struct memory_chunk_t)+FENCE) && ((char*)pointer<((char*)memchunk+(int)sizeof(struct memory_chunk_t)+FENCE+(int)memchunk->size)))) return pointer_inside_data_block;
    if((char*)pointer>=((char*)memchunk + (int)memchunk->size + FENCE +sizeof(struct memory_chunk_t)) && (char*)pointer<((char*)memchunk + (int)memchunk->size + 2*FENCE +sizeof(struct memory_chunk_t))) return pointer_inside_fences;

    return pointer_heap_corrupted; // heap_validate(pointer)???
        }

        size_t   heap_get_largest_used_block_size(void)
        {
    if(memory_manager.init==0) return 0;
    if(memory_manager.first_memory_chunk==NULL) return 0;

    if(heap_validate()!=0) return 0;

    struct memory_chunk_t* tmp=NULL;

    tmp=memory_manager.first_memory_chunk;

    int max_size=0;
    while(tmp)
    {
        if(tmp->free==0)
        {
            if((int)tmp->size>(int)max_size)
                max_size=(int)tmp->size;
        }

        if(!tmp->next) break;
        tmp=tmp->next;
    }

    return max_size;
        }
