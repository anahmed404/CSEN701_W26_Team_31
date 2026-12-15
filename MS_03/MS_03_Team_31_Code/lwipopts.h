#ifndef _LWIPOPTS_H
#define _LWIPOPTS_H

// Dual-mode lwIP configuration for Raspberry Pi Pico W:
// - FreeRTOS mode (MS_03_Project via pico_cyw43_arch_lwip_sys_freertos): NO_SYS = 0
// - Bare-metal test mode (test_web_motor_ultrasonic via threadsafe_background): NO_SYS = 1
#if defined(PICO_CYW43_ARCH_FREERTOS) && PICO_CYW43_ARCH_FREERTOS
#define NO_SYS                      0
#define LWIP_SOCKET                 0
#define LWIP_NETCONN                0
#define LWIP_TCPIP_CORE_LOCKING_INPUT 1

#define TCPIP_THREAD_STACKSIZE      1024
#define DEFAULT_THREAD_STACKSIZE    1024
#define DEFAULT_RAW_RECVMBOX_SIZE   8
#define DEFAULT_UDP_RECVMBOX_SIZE   8
#define DEFAULT_TCP_RECVMBOX_SIZE   8
#define DEFAULT_ACCEPTMBOX_SIZE     8
#define TCPIP_MBOX_SIZE             8
#define TCPIP_THREAD_PRIO           4
#define LWIP_TIMEVAL_PRIVATE        0
#else
#define NO_SYS                      1
#define LWIP_SOCKET                 0
#define LWIP_NETCONN                0
#endif

#define MEM_LIBC_MALLOC             0
#define MEM_ALIGNMENT               4
#define MEM_SIZE                    8000
#define MEMP_NUM_TCP_SEG            64
#define MEMP_NUM_ARP_QUEUE          10
#define PBUF_POOL_SIZE              24

#define LWIP_ARP                    1
#define LWIP_ETHERNET               1
#define LWIP_ICMP                   1
#define LWIP_RAW                    1
#define LWIP_DHCP                   1
#define LWIP_IPV4                   1
#define LWIP_TCP                    1
#define LWIP_UDP                    1
#define LWIP_DNS                    1
#define LWIP_TCP_KEEPALIVE          1
#define LWIP_NETIF_TX_SINGLE_PBUF   1

#define TCP_WND                     (8 * TCP_MSS)
#define TCP_MSS                     1460
#define TCP_SND_BUF                 (12 * TCP_MSS)
#define TCP_SND_QUEUELEN            ((4 * (TCP_SND_BUF) + (TCP_MSS - 1)) / (TCP_MSS))

#define LWIP_NETIF_STATUS_CALLBACK  1
#define LWIP_NETIF_LINK_CALLBACK    1
#define LWIP_NETIF_HOSTNAME         1

#define MEMP_MEM_MALLOC             0
#define DHCP_DOES_ARP_CHECK         0
#define LWIP_DHCP_DOES_ACD_CHECK    0

#endif /* _LWIPOPTS_H */
