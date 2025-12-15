// kernel/net.c
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "net.h"

struct netbuffer net_dev; // Khai báo biến toàn cục cho thiết bị

// Khởi tạo thiết bị
void netinit(void) {
  initlock(&net_dev.lock, "net_dev");
  net_dev.head = 0;
  net_dev.tail = 0;
  net_dev.count = 0;
  printf("Network device initialized\n");
}

// Hàm ghi (User gửi data -> Kernel buffer)
int netwrite(int user_src, uint64 src, int n) {
  struct packet *pkt;

  acquire(&net_dev.lock);

  // Kiểm tra nếu buffer đầy
  if (net_dev.count == NETBUF_MAX) {
    release(&net_dev.lock);
    return -1; // Buffer đầy, trả về lỗi (hoặc có thể sleep)
  }

  // Lấy vị trí ghi hiện tại (tail)
  pkt = &net_dev.buf[net_dev.tail];
  
  // Giới hạn kích thước gói tin theo báo cáo (PACKET_MAX)
  if (n > PACKET_MAX) n = PACKET_MAX;
  
  //ghi lai PID nguoi gui
  pkt->sender_pid = myproc()->pid;

  // Copy data từ user space vào kernel (copyin)
  if (copyin(myproc()->pagetable, pkt->data, src, n) < 0) {
    release(&net_dev.lock);
    return -1;
  }
  
  pkt->len = n;
  // pkt->timestamp = ... (Lấy thời gian nếu cần)

  // Cập nhật vị trí tail theo logic vòng tròn (modulo)
  net_dev.tail = (net_dev.tail + 1) % NETBUF_MAX;
  net_dev.count++;

  release(&net_dev.lock);
  return n; // Trả về số byte đã ghi
}

// Hàm đọc (User nhận data <- Kernel buffer)
int netread(int user_dst, uint64 dst, int n) {
  struct packet *pkt;

  acquire(&net_dev.lock);

  // Kiểm tra nếu buffer rỗng
  if (net_dev.count == 0) {
    release(&net_dev.lock);
    return -1; // Không có dữ liệu
  }

  // Lấy vị trí đọc hiện tại (head)
  pkt = &net_dev.buf[net_dev.head];

  // Nếu buffer có ít dữ liệu hơn n, chỉ đọc số lượng thực tế
  int len = pkt->len;
  if (n < len) len = n;

  // Copy PID ra truoc
  // Ghi vao dia chi dst
  if (copyout(myproc()->pagetable, dst, (char*)&pkt->sender_pid, sizeof(int)) < 0) {
    release(&net_dev.lock);
    return -1;
  }
  
  // Copy data (nam ngay sau 4 bytes PID)
  // Ghi vao dia chi 'dst + sizeof(int)'
  if (copyout(myproc()->pagetable, dst + sizeof(int), pkt->data, len)<0){
    release(&net_dev.lock);
    return -1;
  }
  
  // Cập nhật vị trí head theo logic vòng tròn
  net_dev.head = (net_dev.head + 1) % NETBUF_MAX;
  net_dev.count--;

  release(&net_dev.lock);
  return sizeof(int) + len; // tra ve tong so byte da doc (ca PID header)
}
