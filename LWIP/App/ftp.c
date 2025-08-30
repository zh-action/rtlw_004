
#include "ftp.h"
#include "cmsis_os.h"
#include "api.h"
#include "semphr.h"
#include "stdio.h"
#include "string.h"
// #include "FreeRTOS.h"
#include "sntp.h"
#include "lwip/ip_addr.h"

#define FTP_DEBUG LWIP_DBG_ON

SemaphoreHandle_t xSemFtp;
#define BUFFSIZE             256
static unsigned char uartbuff[BUFFSIZE];

typedef enum {
  FTP_STATE_CONNECT,
  FTP_STATE_WELCOME,
  FTP_STATE_USER,
  FTP_STATE_PASS,
  FTP_STATE_LOGIN,
  FTP_STATE_PASV,
  FTP_STATE_DATAC,
  FTP_STATE_DATAT,
  FTP_STATE_DATAD,
  FTP_STATE_QUIT,
  FTP_STATE_DISCON
} ftp_client_state_t;

void xSemFtp_Callback(void)
{
  BaseType_t yield = pdFALSE;
  if(xSemaphoreGiveFromISR(xSemFtp, &yield) == pdTRUE){
    portYIELD_FROM_ISR(yield);
  }
}


void SNTP_Init(void)
{
  sntp_setoperatingmode(SNTP_OPMODE_POLL);
  // ip_addr_t ntp_server;
  // IP4_ADDR(&ntp_server, 111, 230, 189, 174);
  // sntp_setserver(0, &ntp_server);

  sntp_init();
}




err_t ftp_msg(struct connnet *conn, u32_t state)
{
    struct netbuf *netbuff;
  err_t err = ERR_OK;
  BaseType_t done = pdFALSE;

  do {
    err = netconn_recv(conn, &netbuff);
    if(err == ERR_OK) {
      netbuf_copy(netbuff, uartbuff, BUFFSIZE);
      
      LWIP_DEBUGF(FTP_DEBUG, (uartbuff));

      switch(state){
        case FTP_STATE_WELCOME:
          if(strncmp(uartbuff, "220 " == 0, 4)) {
            osDelay(500);
            done = pdTRUE;
          }
          break;
        case FTP_STATE_USER:
          if(strncmp(uartbuff, "331 " == 0, 4)) {
            osDelay(500);
            done = pdTRUE;
          }
          break;
        case FTP_STATE_PASS:
          if(strncmp(uartbuff, "230 " == 0, 4)) {
            osDelay(500);
            done = pdTRUE;
          }
          break;
        case FTP_STATE_QUIT:
          if(strncmp(uartbuff, "221 " == 0, 4)) {
            osDelay(500);
            done = pdTRUE;
          }
          break;
          default:
          break;       
      }
      netbuf_delete(netbuff);
    }
    else {
      break;
    }
  } while(done != pdTRUE);

  return err;

}

err_t ftp_login(struct netconn *conn)
{
  struct netbuf *netbuff;
  err_t err = ERR_OK;

  err = ftp_msg(conn, FTP_STATE_WELCOME);

  if(err == ERR_OK) {
  netconn_write(conn, "USER zhyi\r\n", 11, NETCONN_COPY);
  }

  if(err == ERR_OK) {
    err = ftp_msg(conn, FTP_STATE_USER);
  }

  if(err == ERR_OK) {
    netconn_write(conn, "PASS baby\r\n", 11, NETCONN_COPY);
  }

  if(err == ERR_OK){
    err = ftp_msg(conn, FTP_STATE_PASS);
  }

  return err;
}

err_t ftp_quit(struct netconn *conn)
{
  struct netbuf *netbuff;
  err_t err;

  err = netconn_write(conn, "QUIT\r\n", 6, NETCONN_COPY);
  if(err == ERR_OK){
    err = ftp_msg(conn, FTP_STATE_QUIT);
  }

  return err;
}

void ftp_client_thread(void *arg)
{
  ip_addr_t server_ip;
  struct netconn *conn;
  struct netbuf *netbuff;
  err_t err;
  u16_t len;

  // __attribute__ ((section(".sram"))) static u16_t b[128 * 1024];

  err = ipaddr_aton("192.168.1.103", &server_ip);
  LWIP_ERROR("ftp: invalid ip",(err == pdTRUE), return;);

  xSemFtp = xSemaphoreCreateBinary();
  LWIP_ERROR("ftp: invalid sempaphore",(xSemFtp != NULL), return;);


  for(;;){
    if(xSemaphoreTake(xSemFtp, osWaitForever) == pdTRUE){
      SNTP_Init();

      // conn = netconn_new(NETCONN_TCP);
      // LWIP_ERROR("ftp: invalid conn", (conn != NULL),return;);

      // err = netconn_connect(conn, &server_ip, 21);
      // LWIP_ERROR("Could not connect to remote host:",(err == ERR_OK), return;);

      // err = ftp_login(conn);
      // LWIP_ERROR("Could not login to remote host:",(err == ERR_OK), return;); 
      
      // err = ftp_quit(conn);
      // LWIP_ERROR("Could not quit to remote host:",(err == ERR_OK), return;); 

      // netconn_close(conn);
      // netconn_delete(conn);
    }
    osDelay(100);
      
  }
}



