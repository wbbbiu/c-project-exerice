#!/bin/bash
# 修正了原图中局域网网关与PC网段不匹配的笔误，确保路由可达

echo "清理历史环境..."
for ns in ns_public ns_r1 ns_r2 ns_r1_pc2 ns_r1_pc3 ns_r1_pc4 ns_r2_pc3 ns_r2_pc2; do
    ip netns del $ns 2>/dev/null
done
ip link del br-wan 2>/dev/null

echo "1. 创建公网 Bridge (10.x.x.x)"
ip link add name br-wan type bridge
ip link set br-wan up

echo "2. 创建公网服务器 (10.0.0.100)"
ip netns add ns_public
ip link add veth_pub type veth peer name veth_pub_br
ip link set veth_pub netns ns_public
ip link set veth_pub_br master br-wan
ip link set veth_pub_br up
ip netns exec ns_public ip addr add 10.0.0.100/24 dev veth_pub
ip netns exec ns_public ip link set veth_pub up
ip netns exec ns_public ip link set lo up

echo "3. 创建 R1 (10.0.0.1) 及其下挂 PC"
ip netns add ns_r1
ip netns exec ns_r1 ip link set lo up
ip link add wan0_r1 type veth peer name wan0_r1_br
ip link set wan0_r1 netns ns_r1
ip link set wan0_r1_br master br-wan
ip link set wan0_r1_br up
ip netns exec ns_r1 ip addr add 10.0.0.1/24 dev wan0_r1
ip netns exec ns_r1 ip link set wan0_r1 up

# R1: 192.168.2.x
ip netns add ns_r1_pc2
ip link add eth0_r1_pc2 type veth peer name lan2_r1
ip link set eth0_r1_pc2 netns ns_r1_pc2
ip link set lan2_r1 netns ns_r1
ip netns exec ns_r1_pc2 ip addr add 192.168.2.2/24 dev eth0_r1_pc2
ip netns exec ns_r1_pc2 ip link set eth0_r1_pc2 up
ip netns exec ns_r1_pc2 ip route add default via 192.168.2.1
ip netns exec ns_r1 ip addr add 192.168.2.1/24 dev lan2_r1
ip netns exec ns_r1 ip link set lan2_r1 up

# R1: 192.168.3.x
ip netns add ns_r1_pc3
ip link add eth0_r1_pc3 type veth peer name lan3_r1
ip link set eth0_r1_pc3 netns ns_r1_pc3
ip link set lan3_r1 netns ns_r1
ip netns exec ns_r1_pc3 ip addr add 192.168.3.2/24 dev eth0_r1_pc3
ip netns exec ns_r1_pc3 ip link set eth0_r1_pc3 up
ip netns exec ns_r1_pc3 ip route add default via 192.168.3.1
ip netns exec ns_r1 ip addr add 192.168.3.1/24 dev lan3_r1
ip netns exec ns_r1 ip link set lan3_r1 up

# R1: 192.168.4.x
ip netns add ns_r1_pc4
ip link add eth0_r1_pc4 type veth peer name lan4_r1
ip link set eth0_r1_pc4 netns ns_r1_pc4
ip link set lan4_r1 netns ns_r1
ip netns exec ns_r1_pc4 ip addr add 192.168.4.2/24 dev eth0_r1_pc4
ip netns exec ns_r1_pc4 ip link set eth0_r1_pc4 up
ip netns exec ns_r1_pc4 ip route add default via 192.168.4.1
ip netns exec ns_r1 ip addr add 192.168.4.1/24 dev lan4_r1
ip netns exec ns_r1 ip link set lan4_r1 up

echo "4. 创建 R2 (10.0.0.2) 及其下挂 PC"
ip netns add ns_r2
ip netns exec ns_r2 ip link set lo up
ip link add wan0_r2 type veth peer name wan0_r2_br
ip link set wan0_r2 netns ns_r2
ip link set wan0_r2_br master br-wan
ip link set wan0_r2_br up
ip netns exec ns_r2 ip addr add 10.0.0.2/24 dev wan0_r2
ip netns exec ns_r2 ip link set wan0_r2 up

# R2: 192.168.3.x
ip netns add ns_r2_pc3
ip link add eth0_r2_pc3 type veth peer name lan3_r2
ip link set eth0_r2_pc3 netns ns_r2_pc3
ip link set lan3_r2 netns ns_r2
ip netns exec ns_r2_pc3 ip addr add 192.168.3.2/24 dev eth0_r2_pc3
ip netns exec ns_r2_pc3 ip link set eth0_r2_pc3 up
ip netns exec ns_r2_pc3 ip route add default via 192.168.3.1
ip netns exec ns_r2 ip addr add 192.168.3.1/24 dev lan3_r2
ip netns exec ns_r2 ip link set lan3_r2 up

# R2: 192.168.2.x
ip netns add ns_r2_pc2
ip link add eth0_r2_pc2 type veth peer name lan2_r2
ip link set eth0_r2_pc2 netns ns_r2_pc2
ip link set lan2_r2 netns ns_r2
ip netns exec ns_r2_pc2 ip addr add 192.168.2.2/24 dev eth0_r2_pc2
ip netns exec ns_r2_pc2 ip link set eth0_r2_pc2 up
ip netns exec ns_r2_pc2 ip route add default via 192.168.2.1
ip netns exec ns_r2 ip addr add 192.168.2.1/24 dev lan2_r2
ip netns exec ns_r2 ip link set lan2_r2 up

echo "拓扑创建完毕！"