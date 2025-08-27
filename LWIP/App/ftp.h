#ifndef __FTP_H__
#define __FTP_H__

// #include "semphr.h"
void ftp_client_thread(void *arg);
void xSemFtp_Callback(void);
// SemaphoreHandle_t xSemFtp;

#endif /* __FTP_H__*/