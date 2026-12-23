/**
  ******************************************************************************
  * @file    main.c
  * @author  fire
  * @version V1.0
  * @date    2015-01-xx
  * @brief   WF-ESP8266 WiFi模块测试
  ******************************************************************************
  * @attention
  *
  * 实验平台:野火STM32 F103-霸道 开发板
  * 论坛    :http://www.firebbs.cn
  * 淘宝    :https://fire-stm32.taobao.com
  *
  ******************************************************************************
  */ 
 
#include "stm32f10x.h"
#include "bsp_usart.h"
#include "stm32f10x_it.h"
#include "bsp_esp8266.h"
#include "bsp_esp8266_test.h"
#include "bsp_dht11.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "./dwt_delay/core_delay.h"
#include "./lcd/bsp_ili9341_lcd.h"
#include "./rtc/bsp_rtc.h"
#include "rc522_config.h"
#include "rc522_function.h"
#include "bsp_TiMbase.h" 
#include "./beep/bsp_beep.h"  
#include "./hc05/bsp_hc05.h"
#include "bsp_adc.h"
#include <stdbool.h>
#include <string.h>

void Reset_task(void);   //复位状态
void Alarm_task(void);   //报警任务
void Water_task(void);   //出水任务
void Warn_task(void);    //警告任务
void Warm_task(void);    //加热任务
void Normal_task(void);  //正常状态
void Suspend_task(void); //暂停状态
void ESP8266send_task(void); //WiFi发送数据
void Sys_Init(void);     //系统初始化
void IC_test ( uint8_t * ID);//IC卡检测

uint8_t Temperature_TH = 50;

volatile uint32_t Reconnect_time = 0; //5s扫描是否断开连接
volatile uint32_t Beep_time = 0;     //1000ms周期频率的蜂鸣器
volatile uint32_t Key_time = 0;      //100ms扫描按键
volatile uint32_t Water_time = 0;    //记录出水时间
volatile uint32_t Warn_time = 0;     //10000ms检测水质
volatile uint32_t Send_time = 0;     //5000ms发送一次数据
struct rtc_time systmtime=
{
0,0,0,1,1,2000,0
};


enum State_flag
{
      Reset_state=0, Normal_state, Suspend_state
};
uint8_t KeyValue[]={0xFF ,0xFF, 0xFF, 0xFF, 0xFF, 0xFF};   // 卡A密钥


extern __IO uint16_t ADC_ConvertedValue[NOFCHANEL];
extern __IO uint32_t TimeDisplay ;

uint8_t State_flag = 0;
uint8_t Search_Card_flag = 0;
uint8_t Hang_Card_flag = 0;
uint8_t Fault_flag = 0;
uint8_t Warn_flag = 0;

uint32_t Water_yield = 0;    //1ms出20ul,以ml为单位，需要除1000
float Water_Quality[NOFCHANEL];
/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main ( void )
{
 
    Sys_Init();
    
    ESP8266_StaTcpinit();                          //对ESP8266进行配置
    
    PcdReset ();
   
  /*设置工作方式*/   
	M500PcdConfigISOType ( 'A' );
    
    while ( 1 )
    {
        if(State_flag == Reset_state)
            Reset_task();  //复位任务
        else if(State_flag == Normal_state)  
        {
            Normal_task();
        }
        else if(State_flag == Suspend_state)
        {
            Suspend_task();
        }
    }
}

/**
  * @brief  系统初始化函数
  * @param  无
  * @retval 无
  */
void Sys_Init(void)
{
    /* 初始化 */
    USART_Config ();                                                      //初始化串口1
    CPU_TS_TmrInit();                                                     //初始化DWT计数器，用于延时函数
    LED_GPIO_Config();                                                    //初始化RGB彩灯
    ESP8266_Init();                                                      //初始化WiFi模块使用的接口和外设
    DHT11_Init ();                                                        //初始化DHT11                                                     //配置 SysTick 为 10ms 中断一次，在中断里读取传感器数据
    
    //LCD 初始化
    ILI9341_Init (); 
    BASIC_TIM_Init();
    Key_GPIO_Config();
    BEEP_GPIO_Config();
    RC522_Init ();
    RTC_NVIC_Config();
    RTC_CheckAndConfig(&systmtime);
    ADCx_Init();
    HC05_Init();
    //其中0、3、5、6 模式适合从左至右显示文字，
    //不推荐使用其它模式显示文字	其它模式显示文字会有镜像效果			
    //其中 6 模式为大部分液晶例程的默认显示方向  
    ILI9341_GramScan ( 6 );

    ILI9341_Clear(0,0,LCD_X_LENGTH,LCD_Y_LENGTH);	/* 清屏，显示全黑 */
    
    
    ILI9341_DispStringLine_EN(LINE(0),"WiFi Waiting.......");
}
/**
  * @brief  复位状态任务函数
  * @param  无
  * @retval 无
  */
void Reset_task(void)
{
    cJSON * json;
    cJSON * json_date;
    cJSON * json_time;
    cJSON * object;
    struct rtc_time set_time;
    
    ILI9341_Clear(0,0,LCD_X_LENGTH,LCD_Y_LENGTH);	/* 清屏，显示全黑 */

    while(1)
    {
        if(Reconnect_time >= 3)
        {
            Reconnect_time = 0;
            ESP8266_reconnect();
            macESP8266_Usart("recet");
        }
        
        json = ESP8266_CheckjsonData();
        if(json != NULL)
        {
//            printf("正在解析");
            
            json_date = cJSON_GetObjectItem(json,"date");
            
            json_time = cJSON_GetObjectItem(json,"time");
            
            object = cJSON_GetObjectItem(json_date,"year");   //年
            set_time.tm_year = object->valueint;
            
            object = cJSON_GetObjectItem(json_date,"mon");    //月
            set_time.tm_mon = object->valueint;
            
            object = cJSON_GetObjectItem(json_date,"mday");   //日
//            set_time.tm_mday = object->valueint;
                         
            object = cJSON_GetObjectItem(json_time,"hour");   //时
            set_time.tm_hour = object->valueint;
//            printf("%d\r\n",object->valueint);
        
            object = cJSON_GetObjectItem(json_time,"min");    //分
            set_time.tm_min = object->valueint;
//            printf("%d\r\n",object->valueint);
      
            object = cJSON_GetObjectItem(json_time,"sec");    //秒
            set_time.tm_sec = object->valueint;
//            printf("%d\r\n",object->valueint);
            
            object = cJSON_GetObjectItem(json,"TH");    //温度阈值
            Temperature_TH = object->valueint;
            
            object = cJSON_GetObjectItem(json,"state");    //状态
//            printf("%s\r\n",object->valuestring);
            if(( bool ) strstr (object->valuestring,"Reset"))
            {
                State_flag = Reset_state;
            }
            if(( bool ) strstr (object->valuestring,"Normal"))
            {
                State_flag = Normal_state;
            }
            if(( bool ) strstr (object->valuestring,"Suspend"))
            {
                State_flag = Suspend_state;
            }
            /*用接收到的时间设置RTC*/
            Time_Adjust(&set_time);
            
            //向备份寄存器写入标志
            BKP_WriteBackupRegister(RTC_BKP_DRX, RTC_BKP_DATA); 
        }
//        LCD_ClearLine(LINE(0));	/* 清除单行文字 */
        ILI9341_DispStringLine_EN(LINE(0),"Reset State.......");
        
//        LCD_ClearLine(LINE(1));	/* 清除单行文字 */
        ILI9341_DispStringLine_EN(LINE(1),"Waiting...........");
        
        if(State_flag != Reset_state)
            break;
    }      
}

/**
  * @brief  正常状态任务函数
  * @param  无
  * @retval 无
  */
void Normal_task(void)
{
    cJSON * json;
    cJSON * object;
    char dispBuff[200];
    char buf[3][200];
    uint8_t ucArray_ID[30];
    static uint8_t Cut_flag = 0;
    // 局部变量，用于保存转换计算后的电压值 	 
    float ADC_ConvertedValueLocal[NOFCHANEL]; 
    Cut_flag = 0;
    HW_flag = 0;
    NT_flag = 0;
    Water_quantity = 0;
    printf("进入正常状态");
    ILI9341_Clear(0,0,LCD_X_LENGTH,LCD_Y_LENGTH);	/* 清屏，显示全黑 */
    ILI9341_DispStringLine_EN(LINE(0),"ID: 2001");
    while(1)
    {
                   
        json = ESP8266_CheckjsonData();
        if(json != NULL)
        {
            
            object = cJSON_GetObjectItem(json,"TH");    //温度阈值
            Temperature_TH = object->valueint;
            
            object = cJSON_GetObjectItem(json,"state");    //状态

            if(( bool ) strstr (object->valuestring,"Reset"))
            {
                State_flag = Reset_state;
            }
            if(( bool ) strstr (object->valuestring,"Normal"))
            {
                State_flag = Normal_state;
            }
            if(( bool ) strstr (object->valuestring,"Suspend"))
            {
                State_flag = Suspend_state;
            }
            if(State_flag != 1)
                break;
        }
        ILI9341_DispStringLine_EN(LINE(8),(char *)ucArray_ID);
        if (TimeDisplay == 1)
        {
            IC_test(ucArray_ID);   //检测卡号
            /* 当前时间 */
            Time_Display( RTC_GetCounter(),&systmtime);
            TimeDisplay = 0;
        }
        if(Reconnect_time >= 20)
        {
            Reconnect_time = 0;
            ESP8266_reconnect();
        }
        
        ADC_ConvertedValueLocal[0] =(float) ADC_ConvertedValue[0]/4096*3.3;
        ADC_ConvertedValueLocal[1] =(float) ADC_ConvertedValue[1]/4096*3.3;
        
        Water_Quality[0]=110*(5-ADC_ConvertedValueLocal[0])/ADC_ConvertedValueLocal[0];
        Water_Quality[1]=110*(5-ADC_ConvertedValueLocal[1])/ADC_ConvertedValueLocal[1];

        if(Warn_time >= 3000)
        {
            Usart_SendString(HC05_USART,"ID:2001\r\n");
            sprintf(dispBuff,"TDS1=%.3f ppm",Water_Quality[0]);
            ILI9341_DispStringLine_EN(LINE(12),dispBuff);
            
            sprintf(dispBuff,"TDS1=%.3f ppm\r\n",Water_Quality[0]);
            Usart_SendString(HC05_USART,(char *)dispBuff);
            
            sprintf(dispBuff,"TDS2=%.3f ppm",Water_Quality[1]);
            ILI9341_DispStringLine_EN(LINE(13),(char *)dispBuff);
            
            sprintf(dispBuff,"TDS2=%.3f ppm\r\n",Water_Quality[1]);
            Usart_SendString(HC05_USART,dispBuff);
            
            Usart_SendString(HC05_USART,"Normal\r\n");
            Warm_task();   //加热
            Warn_time = 0;
        }
        Warn_task();   //警告
        if(Hang_Card_flag == 1)
        {
            Hang_Card_flag = 0;
            sprintf(dispBuff,"{\"ID\":2001,\"Card_number\":%s,\"year\":%d,\"mon\":%d,\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d,,\"Water_yield\":%d,\"start\":\"normal\"}",\
            ucArray_ID,systmtime.tm_year,systmtime.tm_mon,systmtime.tm_mday,systmtime.tm_hour,systmtime.tm_min,systmtime.tm_sec,Water_yield);
//            macESP8266_Usart("%s\r\n",dispBuff);
            
            Water_yield = 0;
            Water_time = 0;
            Water_quantity = 0;
            memset(ucArray_ID,0,sizeof(ucArray_ID));
            LCD_ClearLine(LINE(8));/* 清除单行文字 */
            if(ucTcpClosedFlag)
            {
                Cut_flag  = 1;
                printf("%s\r\n",dispBuff);
                memcpy(buf[0],buf[1],200);
                memcpy(buf[1],buf[2],200);
                memcpy(buf[2],dispBuff,200);
            }
            else
            {
                macESP8266_Usart("%s\r\n",dispBuff);
            }
            
        }
        Water_task();
        if(ucTcpClosedFlag == 0 && Cut_flag == 1)
        {
            Cut_flag  = 0;
            macESP8266_Usart("%s\r\n",buf[0]);
            macESP8266_Usart("%s\r\n",buf[1]);
            macESP8266_Usart("%s\r\n",buf[2]);
        }
        if(Key_time >= 100)
        {
          Key_time = 0;
          key_convert();
             
        }
        Alarm_task();
        ESP8266send_task();
        if(Fault_flag || Warn_flag)
        {
            State_flag = 2;
            break;
        }
    }
}
/**
  * @brief  暂停状态任务函数
  * @param  无
  * @retval 无
  */
void Suspend_task(void)
{
    cJSON * json;
    cJSON * object;
    char dispBuff[50];
    float ADC_ConvertedValueLocal[NOFCHANEL]; 
    HW_flag = 0;
    NT_flag =0;
    LEDNT(OFF);
    LEDHW(OFF);
    printf("进入暂停状态");
    ILI9341_Clear(0,0,LCD_X_LENGTH,LCD_Y_LENGTH);	/* 清屏，显示全黑 */
    ILI9341_DispStringLine_EN(LINE(0),"ID: 2001");
    while(1)
    {
        ESP8266_reconnect();
        json = ESP8266_CheckjsonData();
        if(json != NULL)
        {
            
            object = cJSON_GetObjectItem(json,"TH");    //温度阈值
            Temperature_TH = object->valueint;
            
            object = cJSON_GetObjectItem(json,"state");    //状态

            if(( bool ) strstr (object->valuestring,"Reset"))
            {
                State_flag = Reset_state;
            }
            if(( bool ) strstr (object->valuestring,"Normal"))
            {
                State_flag = Normal_state;
            }
            if(( bool ) strstr (object->valuestring,"Suspend"))
            {
                State_flag = Suspend_state;
            }
            if(State_flag != Suspend_state)
                break;
        }
        if(Key_time >= 100)
        {
          Key_time = 0;
          key_convert();
             
        } 
        ADC_ConvertedValueLocal[0] =(float) ADC_ConvertedValue[0]/4096*3.3;
        ADC_ConvertedValueLocal[1] =(float) ADC_ConvertedValue[1]/4096*3.3;
        
        Water_Quality[0]=110*(5-ADC_ConvertedValueLocal[0])/ADC_ConvertedValueLocal[0];
        Water_Quality[1]=110*(5-ADC_ConvertedValueLocal[1])/ADC_ConvertedValueLocal[1];

        if(Warn_time >= 3000)
        {
            Usart_SendString(HC05_USART,"ID:2001\r\n");

            
            sprintf(dispBuff,"TDS1=%.3f ppm",Water_Quality[0]);
            ILI9341_DispStringLine_EN(LINE(12),dispBuff);
            
            sprintf(dispBuff,"TDS1=%.3f ppm\r\n",Water_Quality[0]);
            Usart_SendString(HC05_USART,(char *)dispBuff);
            
            sprintf(dispBuff,"TDS2=%.3f ppm",Water_Quality[1]);
            ILI9341_DispStringLine_EN(LINE(13),(char *)dispBuff);
            
            sprintf(dispBuff,"TDS2=%.3f ppm\r\n",Water_Quality[1]);
            Usart_SendString(HC05_USART,dispBuff);
            
            
            
            Warn_time = 0;
        }
        if(Send_time >= 3000)
        {
            Send_time = 0;
            ESP8266send_task();
        }
        if(Fault_flag == 1)
        {
            Alarm_task();
        }
        else if(Warn_flag == 1)
        {
            Warn_task();
        }
        if((Fault_flag == 0)&&(Warn_flag == 0))
        {
            State_flag = Normal_state;
            break;
        }
    }
}

/**
  * @brief  IC卡任务函数
  * @param  无
  * @retval 无
  */
void IC_test ( uint8_t * ID)
{
	uint8_t i;
    char cStr [ 30 ];
    uint8_t ucArray_ID [ 4 ];    /*先后存放IC卡的类型和UID(IC卡序列号)*/                                                                                         
	uint8_t ucStatusReturn;      /*返回状态*/
  
    /* 按照流程操作 RC522 ,否者会导致操作失败 */  
    /*寻卡*/
    if ( ( ucStatusReturn = PcdRequest ( PICC_REQALL, ucArray_ID ) ) != MI_OK )
    {
        /*若失败再次寻卡*/
//        printf ( "寻卡失败\n" );
        if(Search_Card_flag == 1)
        {
            Hang_Card_flag = 1;
        }
        Search_Card_flag = 0;
        ucStatusReturn = PcdRequest ( PICC_REQALL, ucArray_ID ); //PICC_REQALL   PICC_REQIDL
    }

    if ( ucStatusReturn == MI_OK  )
    {
//        printf ( "寻卡成功\n" );
    /*防冲撞（当有多张卡进入读写器操作范围时，防冲突机制会从其中选择一张进行操作）*/
        if ( PcdAnticoll ( ucArray_ID ) == MI_OK )                                                                   
        {
            PcdSelect(ucArray_ID);			

            PcdAuthState( PICC_AUTHENT1A, 0x11, KeyValue, ucArray_ID );//校验密码 
            sprintf ( cStr, "%02X%02X%02X%02X",ucArray_ID [0], ucArray_ID [1], ucArray_ID [2],ucArray_ID [3] );
            for(i=0;cStr[i]!=0;i++)
            {
                *(ID+i)=cStr[i];
            }
            PcdHalt();
            Search_Card_flag = 1;
            
        }
    }
    else
        Search_Card_flag = 0;
}
/**
  * @brief  报警任务函数
  * @param  无
  * @retval 无
  */
void Alarm_task(void)
{
    if(WH_flag && WL_flag)
    {
        LEDWH(ON);
        LEDWL(ON);
        LEDM(OFF);
        Fault_flag = 1;
        if(Beep_time <= 400)
        {
            BEEP(ON);
        }
        else 
        {
            BEEP(OFF);
        }
    }
    else if(WH_flag)
    {
        LEDWH(ON);
        LEDWL(OFF);
        LEDM(OFF);
        BEEP(OFF);
        Fault_flag = 0;
    }
    else if(WL_flag)
    {
        LEDWL(ON);
        LEDWH(OFF);
        LEDM(ON);
        BEEP(OFF);
        Fault_flag = 0;
    }
    else
    {
        LEDWH(OFF);
        LEDWL(OFF);
        LEDM(OFF);
         Fault_flag = 0;
    }
}


/**
  * @brief  警告任务函数
  * @param  无
  * @retval 无
  */
void Warn_task(void)
{
    if(Water_Quality[1] > 110)
    {
        Warn_flag = 1;
        if(Beep_time <= 100)
        {
            BEEP(ON);
        }
        else 
        {
            BEEP(OFF);
        }
    }
    else 
    {
        Warn_flag = 0;
        BEEP(OFF);
    }
}
/**
  * @brief  出水任务函数
  * @param  无
  * @retval 无
  */
void Water_task(void)
{
    char dispBuff[100];
    if(Search_Card_flag)
    {
        if(HW_flag)
        {
            LEDHW(ON);
        }
        else
        {
            LEDHW(OFF);
        }
        if(NT_flag)
        {
            LEDNT(ON);
        }
        else
        {
            LEDNT(OFF);
        }
    }
    else 
    {
        Water_quantity = 0;
        HW_flag = 0;
        NT_flag =0;
        LEDNT(OFF);
        LEDHW(OFF);
        
    }
    
    
    if(Water_yield >= Water_quantity)
    {
        Water_yield = Water_quantity;
        Water_time = 0;
        HW_flag = 0;
        NT_flag =0;
        LEDNT(OFF);
        LEDHW(OFF);
    }
    else 
    {
        Water_yield = (Water_time * 20)/1000;
    }
    sprintf(dispBuff,"Set the water yield is: %4d",Water_quantity);
    ILI9341_DispStringLine_EN(LINE(9),dispBuff);
    
    sprintf(dispBuff,"Actual water yield is: %5d",Water_yield);
    ILI9341_DispStringLine_EN(LINE(10),dispBuff);
}



/**
  * @brief  加热任务函数
  * @param  无
  * @retval 无
  */
void Warm_task(void)
{
    char dispBuff[100];
    DHT11_Data_TypeDef DHT11_Data;
    if( DHT11_Read1_TempAndHumidity ( & DHT11_Data ) == SUCCESS)
    {
        
        sprintf(dispBuff,"Hot water Temperature : %d.%d ",DHT11_Data.temp_int, DHT11_Data.temp_deci);
        LCD_ClearLine(LINE(15));	/* 清除单行文字 */
        ILI9341_DispStringLine_EN(LINE(15),dispBuff);
        sprintf(dispBuff,"Hot water threshold : %d",Temperature_TH);
        LCD_ClearLine(LINE(16));	/* 清除单行文字 */
        ILI9341_DispStringLine_EN(LINE(16),dispBuff);
        if(DHT11_Data.temp_int < Temperature_TH)
        {
            LEDTH(ON);
        }
        else 
        {
            LEDTH(OFF);
        }
    }
    if( DHT11_Read2_TempAndHumidity ( & DHT11_Data ) == SUCCESS)
    {
        sprintf(dispBuff,"Warm water Temperature : %d.%d ",DHT11_Data.temp_int, DHT11_Data.temp_deci);
        LCD_ClearLine(LINE(17));	/* 清除单行文字 */
        ILI9341_DispStringLine_EN(LINE(17),dispBuff);
    }
}
/**
  * @brief  WiFi发送信息任务函数
  * @param  无
  * @retval 无
  */
void ESP8266send_task(void)
{
    char dispBuff[200];
    if(Fault_flag && Warn_flag)
    {
//        sprintf(dispBuff,"{\"ID\":2001,\"Campus card number\":%s,\"year\":%d,\"mon\":%d,\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d,\"breakdown\":\"Error1\",\"caution\":\"Warning1\"}",\
//        ucArray_ID,set_time.tm_year,set_time.tm_mon,set_time.tm_mday,set_time.tm_hour,set_time.tm_min,set_time.tm_sec);
        
        sprintf(dispBuff,"{\"ID\":2001,\"year\":%d,\"mon\":%d,\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d,\"breakdown\":\"Error1\",\"caution\":\"Warning1\"}",\
        systmtime.tm_year,systmtime.tm_mon,systmtime.tm_mday,systmtime.tm_hour,systmtime.tm_min,systmtime.tm_sec);
        Usart_SendString(HC05_USART,"Error1");
        Usart_SendString(HC05_USART,"Warning1");
        macESP8266_Usart("%s\r\n",dispBuff);
        
    }
    else if(Fault_flag == 1)
    {
        sprintf(dispBuff,"{\"ID\":2001,\"year\":%d,\"mon\":%d,\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d,\"breakdown\":\"Error1\"}",\
        systmtime.tm_year,systmtime.tm_mon,systmtime.tm_mday,systmtime.tm_hour,systmtime.tm_min,systmtime.tm_sec);
        macESP8266_Usart("%s\r\n",dispBuff);
        Usart_SendString(HC05_USART,"Error1");
    }
    else if(Warn_flag == 1)
    {
        sprintf(dispBuff,"{\"ID\":2001,\"year\":%d,\"mon\":%d,\"day\":%d,\"hour\":%d,\"min\":%d,\"sec\":%d,\"caution\":\"Warning1\"}",\
        systmtime.tm_year,systmtime.tm_mon,systmtime.tm_mday,systmtime.tm_hour,systmtime.tm_min,systmtime.tm_sec);
        macESP8266_Usart("%s\r\n",dispBuff);
        Usart_SendString(HC05_USART,"Warning1");
    }
}

