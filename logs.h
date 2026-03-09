/********************************************************************
 ********************************************************************
 * @file logs.h
 * @brief Cabecera de logs.c
 * @author dvmc
 * @date 05-IX-07
 *          
 ********************************************************************
 ********************************************************************/
#ifndef __LOGS_H__
#define __LOGS_H__

/** PROTOTIPOS DE FUNCIONES **/
void initLog();
void closeLog();
void writeLog(char *info, int level, int debug);
void initLogConexion();
void writeLogConexion(char *info, int debug);
void initLogAudit();//5.99T
void writeLogAudit(char *info); //5.99T
#endif
