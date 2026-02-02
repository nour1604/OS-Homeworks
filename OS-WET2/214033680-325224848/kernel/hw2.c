#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/sched.h>
#include <linux/capability.h>
#include <linux/cred.h>
#include <linux/syscalls.h>
//#include <linux/signal.h>
//#include <linux/sched/signal.h>
//#include <linux/pid.h>


asmlinkage long sys_hello(void) {
    printk("Hello, World!\n");
    return 0;
}


long sys_set_sec(int sword, int midnight, int clamp, int duty, int isolate) {

    if (sword < 0 || midnight < 0 || clamp < 0 || duty < 0 || isolate < 0) {
        return -EINVAL;
    }


    if (!uid_eq(current->cred->euid, KUIDT_INIT(0))) {
        return -EPERM;
    }


    sword    = sword    ? 1 : 0;
    midnight = midnight ? 1 : 0;
    clamp    = clamp    ? 1 : 0;
    duty     = duty     ? 1 : 0;
    isolate  = isolate  ? 1 : 0;


    current->clearance = (char)(
        (sword << 0) |
        (midnight << 1) |
        (clamp << 2) |
        (duty << 3) |
        (isolate << 4)
    );

    return 0;
}


long sys_get_sec(char clr) {
    char clearance = current->clearance;

    switch (clr) {
        case 's':
            return (clearance & (1 << 0)) ? 1 : 0;
        case 'm':
            return (clearance & (1 << 1)) ? 1 : 0;
        case 'c':
            return (clearance & (1 << 2)) ? 1 : 0;
        case 'd':
            return (clearance & (1 << 3)) ? 1 : 0;
        case 'i':
            return (clearance & (1 << 4)) ? 1 : 0;
        default:
            return -EINVAL;
    }
}

long sys_check_sec(pid_t pid, char clr) {
    struct pid *pid_struct;
    struct task_struct *target_task;
    char wanted_bit;

    switch (clr) {
        case 's': wanted_bit = 1 << 0; break;
        case 'm': wanted_bit = 1 << 1; break;
        case 'c': wanted_bit = 1 << 2; break;
        case 'd': wanted_bit = 1 << 3; break;
        case 'i': wanted_bit = 1 << 4; break;
        default: return -EINVAL; // Invalid clr
    }

    if (pid < 0) return -ESRCH;
    pid_struct = find_vpid(pid);
    if (!pid_struct) return -ESRCH;

    target_task = pid_task(pid_struct, PIDTYPE_PID);
    if (!target_task) return -ESRCH;


    if (!(current->clearance & wanted_bit)) return -EPERM;


    return (target_task->clearance & wanted_bit) ? 1 : 0;
}

long sys_flip_sec_branch(int height, char clr) {
    struct task_struct *parent = current->real_parent;
    int count = 0;
    char bit;

    if (height <= 0)
        return -EINVAL;

    switch (clr) {
        case 's': bit = 1 << 0; break;
        case 'm': bit = 1 << 1; break;
        case 'c': bit = 1 << 2; break;
        case 'd': bit = 1 << 3; break;
        case 'i': bit = 1 << 4; break;
        default: return -EINVAL;
    }


    if (!(current->clearance & bit))
        return -EPERM;


    while (height-- > 0 && parent && parent->pid != 0) {

        if (!(parent->clearance & bit)) {
            parent->clearance |= bit;  // set bit
            count++;
        } else {
            parent->clearance &= ~bit; // clear bit
        }

        parent = parent->real_parent;
    }

    return count;
}




