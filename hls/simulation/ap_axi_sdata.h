#ifndef SOBEL_SIMULATION_AP_AXI_SDATA_H
#define SOBEL_SIMULATION_AP_AXI_SDATA_H

#include <ap_int.h>

template <int DataWidth, int UserWidth, int IdWidth, int DestWidth>
struct ap_axiu {
    ap_uint<DataWidth> data;
    ap_uint<(DataWidth + 7) / 8> keep;
    ap_uint<(DataWidth + 7) / 8> strb;
    ap_uint<UserWidth> user;
    ap_uint<1> last;
    ap_uint<IdWidth> id;
    ap_uint<DestWidth> dest;
};

#endif
