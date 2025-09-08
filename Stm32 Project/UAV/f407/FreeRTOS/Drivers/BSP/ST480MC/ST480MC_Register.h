#ifndef __ST480MC_REG_H
#define __ST480MC_REG_H

#define ST480MC_Address         0x0C    /* ST480MC IIC器件地址(A0 = 0时) */
#define ST480MC_Address_Write   ((ST480MC_Address << 1) | 0x00)
#define ST480MC_Address_Read   ((ST480MC_Address << 1) | 0x01)

#define ST480MC_RESET           0XF0    /* ST480MC 复位命令 */
#define ST480MC_READ_REG        0X50    /* ST480MC 读寄存器 */
#define ST480MC_WRITE_REG       0X60    /* ST480MC 写寄存器 */
#define ST480MC_READ_DATA       0X4F    /* ST480MC 读取全部数据(zxyt) */
#define ST480MC_BURST_MODE      0X1F    /* ST480MC 突发模式读取数据(zxyt) */
#define ST480MC_SINGLE_MODE     0X3F    /* ST480MC 单次测量读取数据(zxyt) */

#endif
