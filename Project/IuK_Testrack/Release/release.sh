#!/bin/bash
BUILD_PATH='build'
IUK_PATH='IuK_files'
IUK_SERVICES_PATH=$BUILD_PATH'/'$IUK_PATH'/etc/systemd/system/'
IUK_JSON_PATH=$BUILD_PATH'/'$IUK_PATH'/sp21'
EXE_PATH=$BUILD_PATH'/'$IUK_PATH'/bin'

rm -r -f $BUILD_PATH

mkdir $BUILD_PATH
(cd .. && make clean && make -j4)

VERSION="$(cat ../System_Monitor/sysmon.cpp | grep "#define SYSTEM_VERSION" | grep -o '".*"' | tr -d '"')"
DATE="$(date --rfc-3339=seconds)"

./IuK_config_template.sh $DATE $VERSION > $BUILD_PATH'/IuK_config.sh'
./IuK_valid_template.sh > $BUILD_PATH'/IuK_valid.sh'

cp -r $IUK_PATH $BUILD_PATH
cp ../lan_manager $EXE_PATH
cp -r ../Lan_Manager/web $EXE_PATH
cp ../sysmon $EXE_PATH
cp ../power_manager $EXE_PATH
cp ../peripherals $EXE_PATH
cp ../Streamer/streamer $EXE_PATH
cp ../lin_sniffer $EXE_PATH
cp ../Streamer/streamer $EXE_PATH
cp ../Streamer/cam_discon.jpg $BUILD_PATH'/'$IUK_PATH
cp ../Streamer/cam_discon.jpg $BUILD_PATH'/'$IUK_PATH
cp ../Lan_Manager/lan_manager.service $IUK_SERVICES_PATH
cp ../System_Monitor/sysmon.service $IUK_SERVICES_PATH
cp ../Power_Manager/power_manager.service $IUK_SERVICES_PATH
cp ../Peripherals/peripherals.service $IUK_SERVICES_PATH
cp ../Streamer/stream.service $IUK_SERVICES_PATH
cp ../Lin_Sniffer/lin_sniffer.service $IUK_SERVICES_PATH
cp ../Streamer/stream.service $IUK_SERVICES_PATH
cp ../SmartRack_manuals.zip $EXE_PATH'/web'

cp -r sys_pack $BUILD_PATH
cp announcement.html $EXE_PATH'/web'

ZIP_VERSION="$(echo $VERSION | tr . _)"

ZIP_NAME='upgrade_v'$ZIP_VERSION'_update_pi.zip'
echo $ZIP_NAME

(cd build && zip -ro $ZIP_NAME $IUK_PATH sys_pack IuK_valid.sh IuK_config.sh)