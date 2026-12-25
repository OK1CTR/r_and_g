/**
 * @file       com_web.h
 * @author     OK1CTR
 * @date       Dec 25, 2026
 * @brief      Web server communication driver
 *
 * @addtogroup grComWeb
 * @{
 */

#ifndef _COM_WEB_H_
#define _COM_WEB_H_
 
/* Includes ------------------------------------------------------------------*/

#include <stdint.h>

/* Functions -----------------------------------------------------------------*/
 
namespace web
{

/**
 * @brief Initialize the web server module
 */
void init(void);

/**
 * @brief Server module regular job
 */
void job(void);

}  /* namespace web */

/* ---------------------------------------------------------------------------*/
 
#endif  /* _COM_WEB_H_ */
 
/** @} */
