#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "adc.h"

#define SAADC_CHANNEL_COUNT 3
static int16_t  sample[SAADC_CHANNEL_COUNT];

static nrfx_saadc_channel_t channel[3] = {
    NRFX_SAADC_DEFAULT_CHANNEL_SE(SAADC_PA8_PIN, 0),
    NRFX_SAADC_DEFAULT_CHANNEL_SE(SAADC_PA5_PIN, 1),
    NRFX_SAADC_DEFAULT_CHANNEL_SE(SAADC_PA4_PIN, 2),
};


void saadc_event_handler(nrfx_saadc_evt_t const *p_event)
{
    if (p_event->type == NRFX_SAADC_EVT_DONE) {
        nrfx_saadc_abort();
        nrfx_saadc_uninit(); 
    }
}

void configure_saadc(void)
{    
    IRQ_CONNECT(DT_IRQN(DT_NODELABEL(adc)),
                DT_IRQ(DT_NODELABEL(adc), priority),
                nrfx_isr, nrfx_saadc_irq_handler, 0);
            
    nrfx_err_t err = nrfx_saadc_init(DT_IRQ(DT_NODELABEL(adc), priority));
    if (err != NRFX_SUCCESS) {
    printk("nrfx_saadc_mode_trigger error: %08x", err);
    return;
    }
   for (int i = 0; i < SAADC_CHANNEL_COUNT; i++) {
        channel[i].channel_config.gain = NRF_SAADC_GAIN1_6;
    }

        err = nrfx_saadc_channels_config(&channel, SAADC_CHANNEL_COUNT);
        if (err != NRFX_SUCCESS) {
        printk("nrfx_saadc_channels_config error: %08x", err);
        return;
        }

    err = nrfx_saadc_simple_mode_set(BIT(0) | BIT(1) | BIT(2),
                                    NRF_SAADC_RESOLUTION_12BIT,
                                    NRF_SAADC_OVERSAMPLE_DISABLED,
                                    saadc_event_handler);
    if (err != NRFX_SUCCESS) {
    printk("nrfx_saadc_simple_mode_set error: %08x", err);
    return;
    }

    err = nrfx_saadc_buffer_set(&sample, SAADC_CHANNEL_COUNT);
    if (err != NRFX_SUCCESS) {
    printk("nrfx_saadc_buffer_set error: %08x", err);
    return;
    }
}

uint16_t ADC_data(uint32_t channel)
{
	uint16_t adc_mV= 0;
    configure_saadc(); 
    k_sleep(K_MSEC(100));
    nrfx_err_t err = nrfx_saadc_mode_trigger();
    if (err != NRFX_SUCCESS) {
        printk("nrfx_saadc_mode_trigger error: %08x", err);
        return;
    }

/*     for (int i = 0; i < SAADC_CHANNEL_COUNT; i++) {
        int battery_voltage = ((600*6) * sample[i]) / ((1<<12));
        printk("adc_mV(%d): %d mV\n",i,battery_voltage);
        adc_mV = battery_voltage;  
    } */
    if(channel==SAADC_PA8_PIN)
    {
        int battery_voltage = ((600*6) * sample[0]) / ((1<<12));
        printk("adc_mV(%d): %d mV\n",0,battery_voltage);
        adc_mV = battery_voltage;  
    }
    if(channel==SAADC_PA5_PIN)
    {
        int battery_voltage = ((600*6) * sample[1]) / ((1<<12));
        printk("adc_mV(%d): %d mV\n",1,battery_voltage);
        adc_mV = battery_voltage;  
    }
     if(channel==SAADC_PA4_PIN)
    {
        int battery_voltage = ((600*6) * sample[2]) / ((1<<12));
        printk("adc_mV(%d): %d mV\n",2,battery_voltage);
        adc_mV = battery_voltage;  
    }       
	return 0;
}