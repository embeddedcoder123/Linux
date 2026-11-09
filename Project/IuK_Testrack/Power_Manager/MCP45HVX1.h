#ifndef MCP45HVX1_H
#define MCP45HVX1_H

namespace mcp45hvx1
{
    enum POT_DEVICE { UVAR_POT = 0x3C, UEXT_POT = 0x3E };

    class MCP45HVX1
    {
        uint16_t UVAR_value;

        bool var_active;
        bool ext_active;

        bool check_tcon(POT_DEVICE dev);
        uint8_t read_register(POT_DEVICE dev, uint8_t addr);
        bool write_wiper_register(POT_DEVICE dev, uint8_t value);

    public:
        MCP45HVX1(uint16_t uvar);
        void actuate_uvar(uint16_t measured_voltage);
        void actuate_uext(uint16_t measured_voltage);
        void set_exp_Uvar(uint16_t new_value);
        bool is_var_pot_active();
        bool is_ext_pot_active();
    };
}

#endif // MCP45HVX1_H
