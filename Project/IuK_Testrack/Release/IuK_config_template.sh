#!/bin/bash
DATE=$1
TIME=$2
VERSION=$3

cat << EOF
#!/bin/bash
result=\$(ls /var/lib/)
if [[ \$result == *"docker"* ]]; then
    echo "Removing docker folder... This will take a few minutes!"
    sudo rm -rf /var/lib/docker > /dev/null 2>&1
    echo "Uninstalling docker..."
    sudo apt remove -y docker.io > /dev/null 2>&1
else
    echo "Docker has been already removed."
fi

echo "Preparing for update..."

echo "Setting date to to $DATE to ensure compilation correctitude..."
sudo date -s "$DATE $TIME" > /dev/null 2>&1

echo "Updating to IuK Microservices to version $VERSION..."

sudo systemctl stop power_manager
sudo systemctl stop testbench_controller
sudo systemctl stop peripherals
sudo systemctl stop lan_manager
sudo systemctl stop sysmon
sudo systemctl stop lin_sniffer
sudo systemctl stop streamer

sudo /bin/mkdir /IuK > /dev/null 2>&1
sudo /bin/rm -rf /IuK/bin
sudo /bin/cp -rf IuK_files/bin /IuK
sudo /bin/cp -rf IuK_files/sp21 /IuK
sudo rm /etc/systemd/system/testbench_controller.service
sudo /bin/cp -rf IuK_files/etc/systemd/system/* /etc/systemd/system
sudo /bin/cp -rf sys_pack/boot/* /boot
sudo /bin/cp -f /sys_pack/autostart /etc/xdg/lxsession/LXDE-pi/autostart

sudo systemctl enable power_manager
sudo systemctl enable peripherals
sudo systemctl enable lan_manager
sudo systemctl enable sysmon
sudo systemctl enable lin_sniffer
sudo systemctl enable streamer

sudo systemctl start power_manager
sudo systemctl start peripherals
sudo systemctl start lan_manager
sudo systemctl start sysmon
sudo systemctl start lin_sniffer
sudo systemctl start streamer

echo "Updating ethernet configuration..."
sudo /bin/cp -rf IuK_files/cam_discon.jpg /

echo "Deactivating DHCP service..."
sudo systemctl stop dhcpcd.service > /dev/null 2>&1
sudo systemctl disable dhcpcd.service > /dev/null 2>&1

result=\$(sudo i2cdetect -y 11 | grep " 45 ")
if [[ \$result == *" 45 "* ]]; then
    echo "Checking additional ethernet interfaces..."

    result=\$(sudo ethtool -d eth1 | grep HW_CFG)
    if [[ \$result == *"0x00300010"* ]]; then
        echo "Updating eth1 firmware..."
    	sudo ethtool -E eth1 magic 0x78F3 offset 0 length 512 < sys_pack/OTP_default_dump.bin
    else
    	echo "eth1 firmware has already been updated!"
    fi
else
    echo "Skipping configuration of additional ethernet interfaces!"
fi

echo "Deactivating UART terminal service..."
sudo systemctl mask serial-getty@ttyS0.service

echo "Activating wicd service..."
sudo systemctl enable wicd.service

echo "Cleaning up update temp files..."
sudo rm -rf IuK_files/
sudo rm -rf deps/
sudo rm -rf sys_pack/
sudo rm upgrade_v4_*
sudo rm IuK_config.sh

EOF