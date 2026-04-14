#include "Key.h"                  // Device header
#include "ebtn.h"

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  */
void Key_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		//开启GPIOB的时钟
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);						//将PB1和PB11引脚初始化为上拉输入
}


/* 1. 定义按键参数实例 */
// 参数宏: EBTN_PARAMS_INIT(
//     按下消抖时间ms, 释放消抖时间ms,
//     单击有效最短按下时间ms, 单击有效最长按下时间ms,
//     多次单击最大间隔时间ms,
//     长按(KeepAlive)事件周期ms (0禁用),
//     最大连续有效点击次数 (e.g., 1=单击, 2=双击, ...)
// )
const ebtn_btn_param_t key_param_normal = EBTN_PARAMS_INIT(
    20,     // time_debounce: 按下稳定 20ms
    20,     // time_debounce_release: 释放稳定 20ms
    50,     // time_click_pressed_min: 最短单击按下 50ms
    500,    // time_click_pressed_max: 最长单击按下 500ms (超过则不算单击)
    300,    // time_click_multi_max: 多次单击最大间隔 300ms (两次点击间隔超过则重新计数)
    500,    // time_keepalive_period: 长按事件周期 500ms (按下超过 500ms 后，每 500ms 触发一次)
    5       // max_consecutive: 最多支持 5 连击
);

/* 2. 定义静态按键列表 */
// 宏: EBTN_BUTTON_INIT(按键ID, 参数指针)
ebtn_btn_t static_buttons[] = {
    EBTN_BUTTON_INIT(1, &key_param_normal), // KEY1, ID=1, 使用 'key_param_normal' 参数
    EBTN_BUTTON_INIT(2, &key_param_normal), // KEY2, ID=2, 也使用 'key_param_normal' 参数
};

/* 3. 定义静态组合按键列表 (可选) */
// 宏: EBTN_BUTTON_COMBO_INIT(按键ID, 参数指针)
ebtn_btn_combo_t static_combos[] = {
    // 假设 KEY1+KEY2 组合键
    EBTN_BUTTON_COMBO_INIT(101, &key_param_normal), // 组合键, ID=101 (必须与普通按键ID不同)
};


/* 1. 实现获取按键状态的回调函数 */
// 函数原型: uint8_t (*ebtn_get_state_fn)(struct ebtn_btn *btn);
uint8_t my_get_key_state(struct ebtn_btn *btn) {
    // 根据传入的按钮实例中的 key_id 判断是哪个物理按键
    switch (btn->key_id) {
        case 1: // 请求读取 KEY1 的状态
            // 假设 KEY1 接在 PA2，按下为低电平 (返回 1 代表按下)
            return (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) == RESET );
        case 2: // 请求读取 KEY2 的状态
            // 假设 KEY2 接在 PB1，按下为低电平
            return (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == RESET);
        // ... 可以添加更多按键的读取逻辑 ...
        default:
            // 对于库内部处理组合键等情况，或者未知的 key_id，安全起见返回 0 (未按下)
            return 0;
    }
    // 注意：返回值 1 表示 "活动/按下"，0 表示 "非活动/释放"
}

/* 2. 实现处理按键事件的回调函数 */
// 函数原型: void (*ebtn_evt_fn)(struct ebtn_btn *btn, ebtn_evt_t evt);
void my_handle_key_event(struct ebtn_btn *btn, ebtn_evt_t evt) {
    uint16_t key_id = btn->key_id;                 // 获取触发事件的按键 ID
    uint16_t click_cnt = ebtn_click_get_count(btn); // 获取连击次数 (仅在 ONCLICK 事件时有意义)
    // uint16_t kalive_cnt = ebtn_keepalive_get_count(btn); // 获取长按计数 (仅在 KEEPALIVE 事件时有意义)

    // 调试打印 (可选)
    // printf("Key ID: %d, Event: %d", key_id, evt);

    // 根据事件类型进行处理
    switch (evt) {
        case EBTN_EVT_ONPRESS: // 按下事件 (消抖成功后触发一次)
            // printf(" - Pressed\n");
            // 可以在这里处理按下即触发的操作，比如点亮提示灯
            if (key_id == 1) { /* Do something for KEY1 press */
				LED1_Turn();
			}
            break;

        case EBTN_EVT_ONRELEASE: // 释放事件 (消抖成功后触发一次)
            // printf(" - Released\n");
            // 可以在这里处理释放时触发的操作
             if (key_id == 1) { /* Do something for KEY1 release */ }
            break;

        case EBTN_EVT_ONCLICK: // 单击/连击事件 (在释放后，或达到最大连击数，或超时后触发)
            // printf(" - Clicked (%d times)\n", click_cnt);
            // --- 根据 key_id 和 click_cnt 执行不同操作 ---
            if (key_id == 1) { // 如果是 KEY1 触发的 CLICK
                if (click_cnt == 1) {
                    // KEY1 单击
                    // printf("  Action: KEY1 Single Click - Toggle LED1\n");
                    // HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
                } else if (click_cnt == 2) {
                    // KEY1 双击
                    // printf("  Action: KEY1 Double Click - Switch Mode\n");
                }
                // ... 可以继续判断 3击, 4击 ...
            } else if (key_id == 2) { // 如果是 KEY2 触发的 CLICK
                 if (click_cnt == 1) {
                    // KEY2 单击
                    // printf("  Action: KEY2 Single Click - Toggle LED2\n");
                 }
            } else if (key_id == 101) { // 如果是组合键 (KEY1+KEY2) 触发的 CLICK
                if (click_cnt == 1) {
                     // 组合键单击
                     // printf("  Action: Combo Key 101 Single Click - Reset System\n");
                }
            }
            break;

        case EBTN_EVT_KEEPALIVE: // 保持活动/长按事件 (按下持续时间超过阈值后，按周期触发)
            // printf(" - Keep Alive (Long Press, Count: %d)\n", kalive_cnt);
            if (key_id == 1) {
                // KEY1 长按
                // printf("  Action: KEY1 Long Press - Increase Volume\n");
            }
            break;

        default: // 未知事件 (理论上不应发生)
            // printf(" - Unknown Event\n");
            break;
    }
}

int my_system_init(void) {
    // ... 其他硬件和外设初始化 (GPIO, 时钟, 定时器等) ...

    // 初始化 ebtn 库
    int init_ok = ebtn_init(
        static_buttons,                 // 静态按键数组的指针
        EBTN_ARRAY_SIZE(static_buttons), // 静态按键数量 (用宏计算)
        static_combos,                  // 静态组合按键数组的指针 (如果没有，传 NULL, 0)
        EBTN_ARRAY_SIZE(static_combos), // 静态组合按键数量 (如果没有，传 0)
        my_get_key_state,               // 你的状态获取回调函数
        my_handle_key_event             // 你的事件处理回调函数
    );

    if (!init_ok) {
        // 初始化失败，可能是参数错误
//        printf("Error: ebtn_init failed!\n");
        return -1; // 或者进行其他错误处理
    }

    // --- 配置组合键 (如果使用了组合键) ---
    // 1. 找到参与组合的普通按键的内部索引 (Index)
    //    注意：这个内部索引不一定等于你设置的 key_id！
    int key1_index = ebtn_get_btn_index_by_key_id(1); // 获取 KEY1 (ID=1) 的内部索引
    int key2_index = ebtn_get_btn_index_by_key_id(2); // 获取 KEY2 (ID=2) 的内部索引

    // 2. 将这些索引对应的按键添加到组合键定义中
    //    确保索引有效 (>= 0)
    if (key1_index >= 0 && key2_index >= 0) {
        // 假设 static_combos[0] 是我们定义的 ID=101 的组合键
        ebtn_combo_btn_add_btn_by_idx(&static_combos[0], key1_index); // 将 KEY1 添加到组合键
        ebtn_combo_btn_add_btn_by_idx(&static_combos[0], key2_index); // 将 KEY2 添加到组合键
    } else {
//        printf("Warning: Could not find index for combo button setup.\n");
        // 可能需要检查 key_id 是否正确，或者 ebtn_init 是否成功
    }

    // ... 其他初始化代码 ...
    return 0; // 初始化成功
}


void Key_Proc(void)
{
	ebtn_process(uwtick);
}


