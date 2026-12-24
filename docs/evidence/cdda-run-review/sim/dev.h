#ifndef DEV_H
#define DEV_H
extern u64 dev_next; extern bool dev_irq_check;
u32 dev_read(u32 a,int n); void dev_write(u32 a,u32 v,int n); void dev_run(void);
u32 ext_read(u32 p,int n); void ext_write(u32 p,u32 v,int n);
bool dev_irq_pending(void); void dev_take_irq(void);
#endif
