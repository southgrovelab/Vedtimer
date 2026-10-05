/*
 * Vedtimer – firmware för STM32L010C6T6 (schema Rev C)
 *
 * Funktion:
 *   - Tiden ställs in med DIP-switch SW4 1–6, MINUTES_PER_SWITCH per aktiverad switch.
 *   - DIP-switch 8 slår på/av vibrationsmotorn.
 *   - Tryck på SW2 startar timern. Nytt tryck under nedräkningen startar om
 *     timern med aktuell DIP-inställning.
 *   - När tiden gått ut blinkar D4 och (om aktiverad) motorn ger två pulspar.
 *     Tryck på SW2 under larmet avbryter det. Annars återgår allt till
 *     viloläge efter ALARM_DURATION_MS.
 *
 * Strömsparande: MCU:n ligger i Stop-läge med RTC igång (LSE 32,768 kHz)
 * hela tiden utom när knappen hanteras eller larmet pågår.
 *
 * Pinnar:
 *   PA0  TIM2_CH1 (AF2)  PWM till motor via Q1
 *   PB1  utgång          lysdiod D4 (aktiv hög)
 *   PC13 ingång/EXTI13   SW2 (aktiv låg, extern pull-up R3)
 *   PA3–PA7, PB0         DIP 1–6 (aktiv låg, interna pull-ups bara vid avläsning)
 *   PA8                  DIP 8, motor på/av (aktiv låg)
 *   PA9  USART2_TX (AF4) statusutskrifter
 */
#include "stm32l0xx.h"
#include "config.h"

/* ---- Hjälpmakron för GPIO ---------------------------------------------- */

#define GPIO_MODE_INPUT   0U
#define GPIO_MODE_OUTPUT  1U
#define GPIO_MODE_AF      2U
#define GPIO_MODE_ANALOG  3U

#define GPIO_PULL_NONE    0U
#define GPIO_PULL_UP      1U

static void gpio_mode(GPIO_TypeDef *port, uint32_t pin, uint32_t mode)
{
    port->MODER = (port->MODER & ~(3U << (pin * 2U))) | (mode << (pin * 2U));
}

static void gpio_pull(GPIO_TypeDef *port, uint32_t pin, uint32_t pull)
{
    port->PUPDR = (port->PUPDR & ~(3U << (pin * 2U))) | (pull << (pin * 2U));
}

static void gpio_af(GPIO_TypeDef *port, uint32_t pin, uint32_t af)
{
    uint32_t idx = pin >> 3;
    uint32_t shift = (pin & 7U) * 4U;
    port->AFR[idx] = (port->AFR[idx] & ~(0xFU << shift)) | (af << shift);
    gpio_mode(port, pin, GPIO_MODE_AF);
}

/* ---- Pinnar -------------------------------------------------------------- */

#define LED_PORT        GPIOB
#define LED_PIN         1U
#define MOTOR_PORT      GPIOA
#define MOTOR_PIN       0U
#define BUTTON_PORT     GPIOC
#define BUTTON_PIN      13U
#define MOTOR_SW_PORT   GPIOA
#define MOTOR_SW_PIN    8U
#define LOG_TX_PORT     GPIOA
#define LOG_TX_PIN      9U

typedef struct {
    GPIO_TypeDef *port;
    uint32_t pin;
} pin_t;

/* DIP-switch 1–6 i den ordning de sitter på SW4. */
static const pin_t time_switches[] = {
    { GPIOA, 3U },  /* DIP1 */
    { GPIOA, 4U },  /* DIP2 */
    { GPIOA, 5U },  /* DIP3 */
    { GPIOA, 6U },  /* DIP4 */
    { GPIOA, 7U },  /* DIP5 */
    { GPIOB, 0U },  /* DIP6 */
};
#define NUM_TIME_SWITCHES (sizeof(time_switches) / sizeof(time_switches[0]))

/* ---- Tillstånd ----------------------------------------------------------- */

typedef enum {
    STATE_IDLE,
    STATE_COUNTING,
} state_t;

static volatile uint32_t ms_ticks;
static volatile uint8_t button_event;
static volatile uint8_t rtc_event;
static state_t state = STATE_IDLE;

/* ---- Avbrott ------------------------------------------------------------- */

void SysTick_Handler(void)
{
    ms_ticks++;
}

void EXTI4_15_IRQHandler(void)
{
    if (EXTI->PR & EXTI_PR_PIF13) {
        EXTI->PR = EXTI_PR_PIF13;
        button_event = 1;
    }
}

static void rtc_clear_wakeup_flag(void)
{
    /* Flaggorna i RTC_ISR nollställs genom att skriva 0; INIT-biten ska behållas. */
    RTC->ISR = ~(RTC_ISR_WUTF | RTC_ISR_INIT) | (RTC->ISR & RTC_ISR_INIT);
}

void RTC_IRQHandler(void)
{
    if (RTC->ISR & RTC_ISR_WUTF) {
        rtc_clear_wakeup_flag();
        rtc_event = 1;
    }
    EXTI->PR = EXTI_PR_PIF20;
}

/* ---- Tid ----------------------------------------------------------------- */

static void systick_start(void)
{
    SysTick_Config(SystemCoreClock / 1000U);
}

static void delay_ms(uint32_t ms)
{
    uint32_t start = ms_ticks;
    while ((ms_ticks - start) < ms) {
        __WFI();
    }
}

/* ---- Statusutskrifter (USART2 TX) ---------------------------------------- */

#if LOG_ENABLED
static void log_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    gpio_af(LOG_TX_PORT, LOG_TX_PIN, 4U);
    USART2->BRR = (SystemCoreClock + 4800U) / 9600U;
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void log_str(const char *s)
{
    while (*s) {
        while (!(USART2->ISR & USART_ISR_TXE)) {
        }
        USART2->TDR = (uint8_t)*s++;
    }
}

static void log_u32(uint32_t v)
{
    char buf[11];
    int i = 10;
    buf[i] = '\0';
    do {
        buf[--i] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v && i > 0);
    log_str(&buf[i]);
}

static void log_flush(void)
{
    while (!(USART2->ISR & USART_ISR_TC)) {
    }
}
#else
static void log_init(void) {}
static void log_str(const char *s) { (void)s; }
static void log_u32(uint32_t v) { (void)v; }
static void log_flush(void) {}
#endif

/* ---- Lysdiod -------------------------------------------------------------- */

static void led_set(int on)
{
    LED_PORT->BSRR = on ? (1U << LED_PIN) : (1U << (LED_PIN + 16U));
}

static void led_blink(uint32_t times, uint32_t on_ms, uint32_t off_ms)
{
    while (times--) {
        led_set(1);
        delay_ms(on_ms);
        led_set(0);
        delay_ms(off_ms);
    }
}

/* ---- Motor (PWM på PA0 via TIM2_CH1) -------------------------------------- */

static void motor_init(void)
{
    uint32_t arr = SystemCoreClock / MOTOR_PWM_HZ - 1U;

    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->CR1 = 0;
    TIM2->PSC = 0;
    TIM2->ARR = arr;
    /* 100 % ger CCR1 > ARR, dvs. utgången är hela tiden hög. */
    TIM2->CCR1 = (arr + 1U) * MOTOR_DUTY_PERCENT / 100U;
    TIM2->CCMR1 = TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1PE; /* PWM-läge 1 */
    TIM2->CCER = TIM_CCER_CC1E;
    TIM2->CR1 = TIM_CR1_ARPE;
    TIM2->EGR = TIM_EGR_UG;
}

static void motor_set(int on)
{
    if (on) {
        if (!(TIM2->CR1 & TIM_CR1_CEN)) {
            TIM2->CNT = 0;
            gpio_af(MOTOR_PORT, MOTOR_PIN, 2U);
            TIM2->CR1 |= TIM_CR1_CEN;
        }
    } else {
        MOTOR_PORT->BSRR = 1U << (MOTOR_PIN + 16U);
        gpio_mode(MOTOR_PORT, MOTOR_PIN, GPIO_MODE_OUTPUT);
        TIM2->CR1 &= ~TIM_CR1_CEN;
    }
}

static void motor_deinit(void)
{
    motor_set(0);
    RCC->APB1ENR &= ~RCC_APB1ENR_TIM2EN;
}

/*
 * Motormönster som en lista av tider: på, av, på, av, ... (ms).
 * Motorn är på under jämna index och av under udda.
 */
static const uint16_t motor_pattern[] = {
    MOTOR_PULSE_MS, MOTOR_PULSE_GAP_MS, MOTOR_PULSE_MS,
    MOTOR_GROUP_PAUSE_MS,
    MOTOR_PULSE_MS, MOTOR_PULSE_GAP_MS, MOTOR_PULSE_MS,
};

static int motor_pattern_active(uint32_t t)
{
    for (uint32_t i = 0; i < sizeof(motor_pattern) / sizeof(motor_pattern[0]); i++) {
        if (t < motor_pattern[i]) {
            return (i % 2U) == 0U;
        }
        t -= motor_pattern[i];
    }
    return 0;
}

/* ---- DIP-switchar ---------------------------------------------------------- */

static void switch_pin_enable(const pin_t *p)
{
    gpio_pull(p->port, p->pin, GPIO_PULL_UP);
    gpio_mode(p->port, p->pin, GPIO_MODE_INPUT);
}

static void switch_pin_disable(const pin_t *p)
{
    /* Analogläge utan pull-up: ingen ström genom switchen och ingen läckning. */
    gpio_mode(p->port, p->pin, GPIO_MODE_ANALOG);
    gpio_pull(p->port, p->pin, GPIO_PULL_NONE);
}

/* Returnerar antal aktiverade tidsswitchar (1–6). *motor_enabled sätts från switch 8. */
static uint32_t read_switches(int *motor_enabled)
{
    static const pin_t motor_sw = { MOTOR_SW_PORT, MOTOR_SW_PIN };
    uint32_t count = 0;

    for (uint32_t i = 0; i < NUM_TIME_SWITCHES; i++) {
        switch_pin_enable(&time_switches[i]);
    }
    switch_pin_enable(&motor_sw);

    delay_ms(2);

    for (uint32_t i = 0; i < NUM_TIME_SWITCHES; i++) {
        if (!(time_switches[i].port->IDR & (1U << time_switches[i].pin))) {
            count++;
        }
    }
    *motor_enabled = !(motor_sw.port->IDR & (1U << motor_sw.pin));

    for (uint32_t i = 0; i < NUM_TIME_SWITCHES; i++) {
        switch_pin_disable(&time_switches[i]);
    }
    switch_pin_disable(&motor_sw);

    return count;
}

/* ---- Knapp ----------------------------------------------------------------- */

static int button_pressed(void)
{
    return !(BUTTON_PORT->IDR & (1U << BUTTON_PIN));
}

/* Väntar tills knappen släppts (max 10 s) och nollställer studsar. */
static void button_wait_release(void)
{
    uint32_t start = ms_ticks;
    while (button_pressed() && (ms_ticks - start) < 10000U) {
        __WFI();
    }
    delay_ms(DEBOUNCE_MS);
    button_event = 0;
}

/* ---- RTC -------------------------------------------------------------------- */

static void rtc_unlock(void)
{
    RTC->WPR = 0xCA;
    RTC->WPR = 0x53;
}

static void rtc_lock(void)
{
    RTC->WPR = 0xFF;
}

static void rtc_init(void)
{
    int lse_ok = 1;

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_DBP;
    while (!(PWR->CR & PWR_CR_DBP)) {
    }

    /* Nollställ RTC-domänen så att vi alltid startar från känt läge. */
    RCC->CSR |= RCC_CSR_RTCRST;
    RCC->CSR &= ~RCC_CSR_RTCRST;

    RCC->CSR = (RCC->CSR & ~RCC_CSR_LSEDRV) | ((uint32_t)LSE_DRIVE << RCC_CSR_LSEDRV_Pos);
    RCC->CSR |= RCC_CSR_LSEON;
    uint32_t start = ms_ticks;
    while (!(RCC->CSR & RCC_CSR_LSERDY)) {
        if ((ms_ticks - start) > LSE_TIMEOUT_MS) {
            lse_ok = 0;
            break;
        }
    }

    if (lse_ok) {
        RCC->CSR = (RCC->CSR & ~RCC_CSR_RTCSEL) | RCC_CSR_RTCSEL_LSE;
    } else {
        /* Reserv: intern LSI. Fungerar, men tiden kan avvika ±10–15 %. */
        RCC->CSR &= ~RCC_CSR_LSEON;
        RCC->CSR |= RCC_CSR_LSION;
        while (!(RCC->CSR & RCC_CSR_LSIRDY)) {
        }
        RCC->CSR = (RCC->CSR & ~RCC_CSR_RTCSEL) | RCC_CSR_RTCSEL_LSI;
    }
    RCC->CSR |= RCC_CSR_RTCEN;

    if (!lse_ok) {
        rtc_unlock();
        RTC->ISR |= RTC_ISR_INIT;
        while (!(RTC->ISR & RTC_ISR_INITF)) {
        }
        RTC->PRER = (127U << 16) | (LSI_HZ / 128U - 1U);
        RTC->ISR &= ~RTC_ISR_INIT;
        rtc_lock();
    }

    /* RTC-väckning går via EXTI-linje 20 (stigande flank). */
    EXTI->IMR |= EXTI_IMR_IM20;
    EXTI->RTSR |= EXTI_RTSR_RT20;
    NVIC_EnableIRQ(RTC_IRQn);

    log_str(lse_ok ? "LSE ok\r\n" : "LSE startade inte, anvander LSI\r\n");
}

static void rtc_wakeup_stop(void)
{
    rtc_unlock();
    RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
    rtc_lock();
    rtc_clear_wakeup_flag();
    EXTI->PR = EXTI_PR_PIF20;
    rtc_event = 0;
}

/* Startar en engångsväckning efter 'seconds' sekunder (1–65536). */
static void rtc_wakeup_start(uint32_t seconds)
{
    rtc_unlock();
    RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
    while (!(RTC->ISR & RTC_ISR_WUTWF)) {
    }
    RTC->WUTR = seconds - 1U;
    /* WUCKSEL = 10x: ck_spre (1 Hz) som klocka för väckningstimern. */
    RTC->CR = (RTC->CR & ~RTC_CR_WUCKSEL) | RTC_CR_WUCKSEL_2;
    rtc_clear_wakeup_flag();
    EXTI->PR = EXTI_PR_PIF20;
    rtc_event = 0;
    RTC->CR |= RTC_CR_WUTIE | RTC_CR_WUTE;
    rtc_lock();
}

/* ---- Stop-läge ---------------------------------------------------------------- */

static void enter_stop(void)
{
    log_flush();
    SysTick->CTRL = 0;

    /* Stop (inte Standby), regulator i lågeffektläge, VREFINT av, snabb väckning. */
    PWR->CR = (PWR->CR & ~PWR_CR_PDDS) | PWR_CR_LPSDSR | PWR_CR_ULP | PWR_CR_FWU | PWR_CR_CWUF;
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;

    __disable_irq();
    if (!button_event && !rtc_event) {
        __DSB();
        __WFI();
    }
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
    __enable_irq();

    /* Efter Stop körs MSI (2,097 MHz) igen, samma som vid start. */
    systick_start();
}

/* ---- Funktioner på hög nivå ---------------------------------------------------- */

static void start_timer(void)
{
    int motor_enabled;
    uint32_t count = read_switches(&motor_enabled);

    if (count == 0U) {
        log_str("Ingen tid installd\r\n");
        rtc_wakeup_stop();
        state = STATE_IDLE;
        led_blink(3, 60, 120);
        return;
    }

    uint32_t minutes = count * MINUTES_PER_SWITCH;
#if TEST_MODE
    uint32_t seconds = minutes;          /* testläge: sekunder i stället för minuter */
#else
    uint32_t seconds = minutes * 60U;
#endif

    rtc_wakeup_start(seconds);
    state = STATE_COUNTING;

    log_str("Timer startad: ");
    log_u32(seconds);
    log_str(" s, motor ");
    log_str(motor_enabled ? "pa\r\n" : "av\r\n");

    led_blink(1, 150, 0);
}

static void run_alarm(void)
{
    int motor_enabled;
    int aborted = 0;
    const uint32_t half_period = 1000U / (2U * LED_BLINK_HZ);

    (void)read_switches(&motor_enabled);
    log_str("Larm\r\n");

    if (motor_enabled) {
        motor_init();
    }

    uint32_t start = ms_ticks;
    for (;;) {
        uint32_t t = ms_ticks - start;
        if (t >= ALARM_DURATION_MS) {
            break;
        }
        if (button_event) {
            aborted = 1;
            break;
        }
        led_set(((t / half_period) % 2U) == 0U);
        if (motor_enabled) {
            motor_set(motor_pattern_active(t));
        }
        __WFI();
    }

    led_set(0);
    if (motor_enabled) {
        motor_deinit();
    }
    if (aborted) {
        log_str("Larm avbrutet\r\n");
        button_wait_release();
    }
    state = STATE_IDLE;
}

static void handle_button(void)
{
    delay_ms(DEBOUNCE_MS);
    if (!button_pressed()) {
        button_event = 0;  /* störning, ingen riktig knapptryckning */
        return;
    }
    button_wait_release();
    start_timer();
}

/* Anropas av startup-koden. Inga C++-konstruktorer används, så den är tom. */
void __libc_init_array(void)
{
}

/* ---- Uppstart -------------------------------------------------------------------- */

static void gpio_init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN | RCC_IOPENR_GPIOCEN;

    /* Efter reset står alla pinnar (utom SWD) i analogläge, vilket är lägst ström. */

    led_set(0);
    gpio_mode(LED_PORT, LED_PIN, GPIO_MODE_OUTPUT);

    MOTOR_PORT->BSRR = 1U << (MOTOR_PIN + 16U);
    gpio_mode(MOTOR_PORT, MOTOR_PIN, GPIO_MODE_OUTPUT);

    /* SW2 på PC13: ingång utan intern pull (R3 sitter på kortet). */
    gpio_pull(BUTTON_PORT, BUTTON_PIN, GPIO_PULL_NONE);
    gpio_mode(BUTTON_PORT, BUTTON_PIN, GPIO_MODE_INPUT);

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13) | SYSCFG_EXTICR4_EXTI13_PC;
    EXTI->FTSR |= EXTI_FTSR_FT13;
    EXTI->IMR |= EXTI_IMR_IM13;
    EXTI->PR = EXTI_PR_PIF13;
    NVIC_EnableIRQ(EXTI4_15_IRQn);
}

int main(void)
{
    systick_start();
    gpio_init();
    log_init();
    log_str("\r\nVedtimer start\r\n");

#if DEBUG_IN_STOP
    RCC->APB2ENR |= RCC_APB2ENR_DBGEN;
    DBGMCU->CR |= DBGMCU_CR_DBG_STOP;
#endif

    rtc_init();

    /* Två snabba blinkningar visar att kortet startat. */
    led_blink(2, 100, 100);

    for (;;) {
        if (button_event) {
            handle_button();
        }
        /* start_timer() nollställer rtc_event, så en ny timer avbryts inte här. */
        if (rtc_event) {
            rtc_wakeup_stop();
            if (state == STATE_COUNTING) {
                run_alarm();
            }
        }
        enter_stop();
    }
}
