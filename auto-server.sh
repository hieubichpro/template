#!/bin/bash
cd listener_template
make clean
make
rm -rf /root/server/extenders/listener_custom_http
cp -r ./dist /root/server/extenders/listener_custom_http

cd ..
cd agent_template
make clean
make
rm -rf /root/server/extenders/beacon_custom_agent
cp -r ./dist /root/server/extenders/beacon_custom_agent
