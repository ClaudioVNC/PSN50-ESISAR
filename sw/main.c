#include "filter_select.h"

#include "sleep.h"
#include "xgpio.h"
#include "xil_printf.h"
#include "xparameters.h"
#include "xstatus.h"

#define SWITCH_CHANNEL 1
#define SELECT_CHANNEL 2
#define SWITCH_MASK UINT32_C(0x0F)
#define POLL_INTERVAL_US 10000

/* Classic BSPs use a device ID; SDT BSPs use a base address. */
#if defined(SDT)
#if !defined(XPAR_XGPIO_0_BASEADDR)
#error "Configure the filter-control AXI GPIO base address from xparameters.h."
#endif
#define FILTER_GPIO_ID XPAR_XGPIO_0_BASEADDR
#else
#if !defined(XPAR_AXI_GPIO_0_DEVICE_ID)
#error "Configure the filter-control AXI GPIO device ID from xparameters.h."
#endif
#define FILTER_GPIO_ID XPAR_AXI_GPIO_0_DEVICE_ID
#endif

int main(void) {
    XGpio gpio;
    filter_selection_t selected = FILTER_ORIGINAL;
    int status = XGpio_Initialize(&gpio, FILTER_GPIO_ID);

    if (status != XST_SUCCESS) {
        xil_printf("ERROR: filter-control AXI GPIO initialization failed (%d).\r\n",
                   status);
        return XST_FAILURE;
    }

    XGpio_SetDataDirection(&gpio, SWITCH_CHANNEL, SWITCH_MASK);
    XGpio_DiscreteWrite(&gpio, SELECT_CHANNEL, (u32)selected);
    XGpio_SetDataDirection(&gpio, SELECT_CHANNEL, 0);
    xil_printf("Filter selection: 0 (original).\r\n");

    while (1) {
        uint32_t switches = XGpio_DiscreteRead(&gpio, SWITCH_CHANNEL);
        filter_selection_t requested = filter_select_from_switches(switches);

        if (requested != selected) {
            XGpio_DiscreteWrite(&gpio, SELECT_CHANNEL, (u32)requested);
            selected = requested;
            xil_printf("Filter selection: %d.\r\n", (int)selected);
        }

        usleep(POLL_INTERVAL_US);
    }
}
