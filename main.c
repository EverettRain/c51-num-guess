#include "utils.h"
#include <stdlib.h>

// 数码管段码地址
#define DIG_PORT P0

// LED 小灯地址
#define LED P1

// LED 小灯位选
sbit L1 = P1^0;     sbit L2 = P1^1;     sbit L3 = P1^2;     sbit L4 = P1^3;
sbit L5 = P1^4;     sbit L6 = P1^5;     sbit L7 = P1^6;     sbit L8 = P1^7;

// 数码管位选
sbit DIG_1 = P2^0;  sbit DIG_2 = P2^1;  sbit DIG_3 = P2^2;  sbit DIG_4 = P2^3;
sbit DIG_5 = P2^4;  sbit DIG_6 = P2^5;  sbit DIG_7 = P2^6;  sbit DIG_8 = P2^7;

// 键盘地址
#define KEY_PORT P3

// 按键定义
sbit K1 = P3^0;     sbit K2 = P3^1;     sbit K3 = P3^2;     sbit K4 = P3^3; 
sbit K5 = P3^4;     sbit K6 = P3^5;     sbit K7 = P3^6;     sbit K8 = P3^7;

// 游戏数据
uchar difficulty = 2;       // 默认猜 2 位数 (1-4)
uchar cursor_pos = 0;       // 当前光标位置 (自右向左增大 0-3)
uchar target_num[4];        // 答案数组
uchar guess_num[4];         // 玩家猜测数组
uchar last_input[4];        // 上一次提交的数字

#define STATE_START   0
#define STATE_PLAYING 1
uchar game_state = STATE_START;

bit debug_mode = 0;
bit flag_key_handled = 1;

uchar random_seed_counter = 0;

uchar display_buffer[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
uchar led_buffer = 0xff;
uchar scan_index = 0;

void delay_ms(uint ms) {
    uint i, j;
    for(i = ms; i > 0; i--)
        for(j = 110; j > 0; j--);
}

/// @return 0(无按键), 1 ~ 8(对应K1 ~ K8)
uchar Scan_Key() {
    uchar key_val = 0;

    if (KEY_PORT != 0xff) {
        delay_ms(10);

        if (KEY_PORT != 0xff) {
            if (K1 == 0) key_val = 1;
            else if (K2 == 0) key_val = 2;
            else if (K3 == 0) key_val = 3;
            else if (K4 == 0) key_val = 4;
            else if (K5 == 0) key_val = 5;
            else if (K6 == 0) key_val = 6;
            else if (K7 == 0) key_val = 7;
            else if (K8 == 0) key_val = 8;

            while (KEY_PORT != 0xff); 
        }
    }
    
    return key_val;
}

void Update_Display_Buffer() {
    uchar i;
    uchar led_mask_left = 0;
    uchar led_mask_right = 0;
	uchar mask;

    if (game_state == STATE_START) {
        // 左屏(4-7)：显示 L + 难度等级
        display_buffer[7] = 0xc7; // 'L'
        display_buffer[6] = 0xff;
        display_buffer[5] = 0xff;
        display_buffer[4] = number_code[difficulty];

        // 右屏(0-3)：显示猜数位数
        for(i = 0; i < 4; i++) {
            display_buffer[i] = i < difficulty ? number_code[8] : 0xff;
        }

        mask = (1 << difficulty) - 1;
        led_mask_right = mask;       // 低4位
        led_mask_left = mask << 4;   // 高4位

        led_buffer = ~(led_mask_left | led_mask_right);
    }
    else {
        for (i = 0; i < 4; i++) {
            // 处理右屏 (当前猜测) 对应 buffer 0-3
            if (guess_num[i] > 9) display_buffer[i] = 0xff;
					else display_buffer[i] = i < difficulty ? number_code[guess_num[i]] : 0xff;

            // 处理左屏 (历史/答案) 对应 buffer 4-7
            if (i < difficulty) {
                if (debug_mode == 1) {
                    display_buffer[i + 4] = number_code[target_num[i]];
                } else {
                    display_buffer[i + 4] = number_code[last_input[i]];
                }
            } else {
                display_buffer[i + 4] = 0xff;
            }
        }

        led_mask_left = 0xf0; 

        led_mask_right = (1 << cursor_pos);

        led_buffer = ~(led_mask_left | led_mask_right);
    }
}

void Timer0_ISC() interrupt 1 {
    TH0 = (uchar)(CALC_RELOAD_16BIT(2) >> 8);
    TL0 = (uchar)(CALC_RELOAD_16BIT(2));
    random_seed_counter++;

    DIG_PORT = 0xff;
    P2 = 0xff; // 需要确认：高 / 低电平有效？

    P2 = ~(1 << scan_index);
    DIG_PORT = display_buffer[scan_index];

    scan_index++;
    if (scan_index > 7) {
        scan_index = 0;
    }

    LED = led_buffer;
}

void main() {
    uchar i;
    // Init System
    TMOD = 0x01;
    TH0 = (uchar)(CALC_RELOAD_16BIT(2) >> 8);
    TL0 = (uchar)(CALC_RELOAD_16BIT(2));
    ET0 = 1;    TR0 = 1;
    EA = 1;
    P3 = 0xff;

    // Main Cycle
    while(1) {
        // Setting Phase
        game_state = STATE_START;
        Update_Display_Buffer();
        while(1) {
            uchar key = Scan_Key();

            if (key == 0) continue;

            if (key == 1) {
                srand(random_seed_counter); 
                for (i = 0; i < 4; i++) target_num[i] = rand() % 10;
                break;
            }
            if (key == 2) difficulty = 2;   // 简单点的重置
            if (key == 3) difficulty = difficulty == 1 ? 1 : difficulty - 1;
            if (key == 4) difficulty = difficulty == 4 ? 4 : difficulty + 1;

            Update_Display_Buffer();
        }

        // Gaming Phase
        game_state = STATE_PLAYING;
        debug_mode = 0;
        cursor_pos = 0;
        for (i = 0; i < 4; i++) last_input[i] = 10;
        for (i = 0; i < 4; i++) guess_num[i] = 0;
        Update_Display_Buffer();
        while(1) {
            uchar key = Scan_Key();

            if (key == 0) continue;

            if (key == 1) {
                debug_mode = !debug_mode;
            } 
            else if (key == 2) {
                game_state = STATE_START;
                break; 
            }
            else if (key == 3) {
                // 当前位左移一位
                cursor_pos = (cursor_pos == difficulty - 1) ? 0 : cursor_pos + 1;
            }
            else if (key == 4) {
                // 保存回答
                for (i = 0; i < 4; i++) last_input[i] = guess_num[i];

                // 比较答案
                {
                    char compare_res = 0; // 0: 相等, 1: 大了, 2: 小了
                    char idx;
                    
                    for (idx = difficulty - 1; idx >= 0; idx--) {
                        if (guess_num[idx] > target_num[idx]) {
                            compare_res = 1;
                            break; 
                        }
                        else if (guess_num[idx] < target_num[idx]) {
                            compare_res = 2;
                            break;
                        }
                    }

                    if (compare_res == 0) {
                        // 猜测成功
                        for(i = 0; i < 6; i++) {
                            uchar j;
                            if (i % 2 == 0) {
                                for(j = 0; j < 8; j++ ) display_buffer[j] = number_code[8];
                                led_buffer = 0xaa;
                            } else {
                                for(j = 0; j < 8; j++) display_buffer[j] = 0xff;
                                led_buffer = 0x55;
                            }
                            delay_ms(500);
                        }
                        game_state = STATE_START;
                        break; 
                    } else {
                        // 猜测失败
                        for (i = 4; i < 8; i++) display_buffer[i] = 0xff;

                        if (compare_res == 1) {
                            display_buffer[4] = char_code[1]; 
                        } else {
                            display_buffer[4] = 0xc7;  // 'L'
                        }

                        delay_ms(1500);

                        Update_Display_Buffer();
                    }
                }
            }
            else if (key == 5) {
                // 当前位右移一位
                cursor_pos = cursor_pos == 0 ? difficulty - 1 : cursor_pos - 1;
            }
            else if (key == 6) {
                // 清除本回合输入
                for (i = 0; i < 4; i++) guess_num[i] = last_input[i];
            }
            else if (key == 7) {
                // 当前位减小一位
                if (guess_num[cursor_pos] > 9) guess_num[cursor_pos] = 0;
                if (guess_num[cursor_pos] == 0) guess_num[cursor_pos] = 9;
                else guess_num[cursor_pos]--;
            }
            else if (key == 8) {
                // 当前位增大一位
                if (guess_num[cursor_pos] > 9) guess_num[cursor_pos] = 0;
                if (guess_num[cursor_pos] == 9) guess_num[cursor_pos] = 0;
                else guess_num[cursor_pos]++;
            }

            Update_Display_Buffer();
        }
    }
}