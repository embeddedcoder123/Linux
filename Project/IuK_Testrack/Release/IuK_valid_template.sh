#!/bin/bash
cat << EOF
#!/bin/bash

error_count=0

result=\$(ls /boot/overlays/ | grep mcp2517fd-can)
if [[ \$result != *"mcp2517fd-can0.dtbo"* ]]; then
    echo "Missing mcp2517fd-can0.dtbo file!"
    error_count=\$((error_count+1))
else
    if [[ \$result != *"mcp2517fd-can1.dtbo"* ]]; then
        echo "Missing mcp2517fd-can1.dtbo file!"
        error_count=\$((error_count+1))
    else
        if [[ \$result != *"mcp2517fd-can2.dtbo"* ]]; then
            echo "Missing mcp2517fd-can2.dtbo file!"
            error_count=\$((error_count+1))
        else
            if [[ \$result != *"mcp2517fd-can3.dtbo"* ]]; then
                echo "Missing mcp2517fd-can3.dtbo file!"
                error_count=\$((error_count+1))
            else
                if [[ \$result != *"mcp2517fd-can4.dtbo"* ]]; then
                    echo "Missing mcp2517fd-can4.dtbo file!"
                    error_count=\$((error_count+1))
                else
                    echo "All CAN drivers present."
                fi
            fi
        fi
    fi
fi

result=\$(cat /boot/config.txt)
if [[ \$result == *"dtoverlay=mcp2517fd-can0"* && \$result == *"dtoverlay=mcp2517fd-can1"* && \$result == *"dtoverlay=mcp2517fd-can2"* && \$result == *"dtoverlay=mcp2517fd-can3"* && \$result == *"dtoverlay=mcp2517fd-can4"* && \$result == *"otg_mode=1"* ]]; then
    echo "The config.txt is valid."
else
    echo "The config.txt is corrupted!"
    error_count=\$((error_count+1))
fi

result=\$(sudo cat /etc/wicd/manager-settings.conf)
if [[ \$result == *"wired_interface = None"* ]]; then
    echo "The /etc/wicd/manager-setting.conf file is valid."
else
    echo "The /etc/wicd/manager-setting.conf file is not valid!"
    error_count=\$((error_count+1))
fi

result=\$(systemctl | grep dhcpcd.service)
if [[ \$result == *"dhcpcd.service"* ]]; then
    echo "The DHCP service is not disabled!"
else
    echo "The DHCP service is disabled."
fi

#echo "Waiting 60s for backend to boot"
#sleep 60s

result=\$(sudo i2cdetect -y 11 | grep " 45 ")
#echo "I2C: \${result}"
if [[ \$result == *" 45 "* ]]; then
    result=$(sudo ethtool -d eth1 | grep HW_CFG)
#    echo \$result
    if [[ \$result != *"0x00300010"* ]]; then
        echo "eth1 firmware valid"
    else
        echo "eth1 firmware not valid"
    fi
else
    echo "Skipping ethernet validation!"
fi

result=\$(ls /var/lib/)
if [[ \$result == *"docker"* ]]; then
    echo "Docker is not removed!"
    error_count=\$((error_count+1))
else
    echo "Docker is removed."
fi

echo "Deleting validation script..."
rm IuK_valid.sh

if [[ \$error_count > 0 ]]; then
    echo "Upgrade completed with \${error_count} error(s)!"
else
    echo "Upgrade completed successfully! Errors: \${error_count}"
fi

EOF