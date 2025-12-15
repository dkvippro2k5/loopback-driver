#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int main() {
    int fd;
    char buf[128];

    // Mở thiết bị net
    fd = open("net", O_RDWR);
    if(fd < 0){
        printf("Receiver: Cannot open net device\n");
        exit(1);
    }

    printf("Receiver: Dang cho tin nhan...\n");

    // Đọc dữ liệu (Hàm này sẽ block/chờ nếu buffer rỗng, 
    // hoặc trả về 0 tùy logic netread của bạn)
    while(1) {
        //doc du lieu (pid + message)
        int total_len = read(fd, buf, sizeof(buf));
        
        if(total_len > 0){
            //Giai ma header
            int *pid_ptr = (int*)buf;
            int sender_pid = *pid_ptr;
            
            //lay tin nhan tu byte thu 4 tro di
            char *msg = buf + sizeof(int);
            
            //dam bao ket thuc chuoi (tru di 4 byte header)
            //chi so mang bat dau tu 0 nen total_len - sizeof(int) la vi tri null
            msg[total_len - sizeof(int)] = 0;
    
            
            printf("Receiver: Da nhan duoc tu [PID %d]: '%s' (len=%d)\n", sender_pid, msg, (int)(total_len-sizeof(int)));
            //break; // 
        } else {
            // Nếu read trả về 0 (buffer rỗng), ta ngủ 1 xíu rồi thử lại
            // để mô phỏng việc chờ đợi
            sleep(10); 
        }
    }

    close(fd);
    exit(0);
}
