#!/bin/bash
cd listener_template
make clean
make
rm -rf /home/tiamo/hack/AdaptixC2/dist/extenders/listener_custom_http
cp -r ./dist /home/tiamo/hack/AdaptixC2/dist/extenders/listener_custom_http

cd ..
cd agent_template
make clean
make
rm -rf /home/tiamo/hack/AdaptixC2/dist/extenders/beacon_custom_agent
# cp -r src_lamperl ./dist
# cp -r src_cpp ./dist
# cp -r src_win10 ./dist
cp -r ./dist /home/tiamo/hack/AdaptixC2/dist/extenders/beacon_custom_agent
