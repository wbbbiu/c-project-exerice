#!/usr/bin/env bash
set -euo pipefail

BRIDGE="brwan"
PUBLIC_NS="public"
ROUTERS=(r1 r2)
HOSTS=(r1h2 r1h3 r1h4 r2h2 r2h3)
ALL_NS=(r1 r2 r1h2 r1h3 r1h4 r2h2 r2h3 public)
LINK_ID=0

# 格式：路由器 路由器接口 路由器IP 主机 主机接口 主机IP 默认网关
LAN_LINKS=(
  "r1 lan2 192.168.2.1/24 r1h2 eth0 192.168.2.2/24 192.168.2.1"
  "r1 lan3 192.168.3.1/24 r1h3 eth0 192.168.3.2/24 192.168.3.1"
  "r1 lan4 192.168.4.1/24 r1h4 eth0 192.168.4.2/24 192.168.4.1"
  "r2 lan2 192.168.2.1/24 r2h2 eth0 192.168.2.2/24 192.168.2.1"
  "r2 lan3 192.168.3.1/24 r2h3 eth0 192.168.3.2/24 192.168.3.1"
)

# 格式：namespace 接口 IP bridge侧接口
WAN_NODES=(
  "r1 wan0 10.0.0.1/24 r1-br"
  "r2 wan0 10.0.0.2/24 r2-br"
  "public eth0 10.0.0.100/24 pub-br"
)

need_root() {
  [[ $EUID -eq 0 ]] || { echo "请使用 sudo/root 运行"; exit 1; }
}

ns_exists() {
  ip netns list | awk '{print $1}' | grep -Fxq "$1"
}

delete_lab() {
  echo "删除旧实验环境……"
  for ns in "${ALL_NS[@]}"; do
    if ns_exists "$ns"; then
      ip netns pids "$ns" 2>/dev/null | xargs -r kill 2>/dev/null || true
      ip netns del "$ns" 2>/dev/null || true
    fi
  done
  ip link del "$BRIDGE" 2>/dev/null || true
  echo "删除完成"
}

create_ns() {
  ip netns add "$1"
  ip -n "$1" link set lo up
}

add_lan() {
  local rns="$1" rif="$2" rip="$3" hns="$4" hif="$5" hip="$6" gw="$7"
  local a="lr${LINK_ID}" b="lh${LINK_ID}"
  LINK_ID=$((LINK_ID+1))

  ip link add "$a" type veth peer name "$b"
  ip link set "$a" netns "$rns"
  ip link set "$b" netns "$hns"

  ip -n "$rns" link set "$a" name "$rif"
  ip -n "$hns" link set "$b" name "$hif"

  ip -n "$rns" addr add "$rip" dev "$rif"
  ip -n "$hns" addr add "$hip" dev "$hif"
  ip -n "$rns" link set "$rif" up
  ip -n "$hns" link set "$hif" up
  ip -n "$hns" route replace default via "$gw" dev "$hif"

  echo "LAN: $hns/$hif($hip) <-> $rns/$rif($rip)"
}

create_bridge() {
  ip link add "$BRIDGE" type bridge
  ip link set "$BRIDGE" up
}

add_to_bridge() {
  local ns="$1" nif="$2" ipaddr="$3" bif="$4"
  local peer="wn${LINK_ID}"
  LINK_ID=$((LINK_ID+1))

  ip link add "$bif" type veth peer name "$peer"
  ip link set "$peer" netns "$ns"
  ip link set "$bif" master "$BRIDGE"
  ip link set "$bif" up

  ip -n "$ns" link set "$peer" name "$nif"
  ip -n "$ns" addr add "$ipaddr" dev "$nif"
  ip -n "$ns" link set "$nif" up

  echo "WAN: $ns/$nif($ipaddr) <-> $BRIDGE/$bif"
}

configure_ns() {
  for r in "${ROUTERS[@]}"; do
    ip netns exec "$r" sysctl -qw net.ipv4.ip_forward=0
    ip netns exec "$r" sysctl -qw net.ipv4.conf.all.rp_filter=0
    ip netns exec "$r" sysctl -qw net.ipv4.conf.default.rp_filter=0
  done
  ip netns exec "$PUBLIC_NS" sysctl -qw net.ipv4.ip_forward=0
  ip netns exec "$PUBLIC_NS" sysctl -qw net.ipv4.conf.all.rp_filter=0
  ip netns exec "$PUBLIC_NS" sysctl -qw net.ipv4.icmp_echo_ignore_all=0
}

create_lab() {
  delete_lab
  echo "创建命名空间……"
  for ns in "${ALL_NS[@]}"; do create_ns "$ns"; done

  echo "创建内网线路……"
  for line in "${LAN_LINKS[@]}"; do
    read -r rns rif rip hns hif hip gw <<< "$line"
    add_lan "$rns" "$rif" "$rip" "$hns" "$hif" "$hip" "$gw"
  done

  echo "创建共享上层网络 10.0.0.0/24……"
  create_bridge
  for line in "${WAN_NODES[@]}"; do
    read -r ns nif ipaddr bif <<< "$line"
    add_to_bridge "$ns" "$nif" "$ipaddr" "$bif"
  done

  configure_ns
  echo "创建完成"
}

show_lab() {
  echo "===== bridge ====="
  ip -br link show "$BRIDGE"
  bridge link show 2>/dev/null || true
  for ns in "${ALL_NS[@]}"; do
    echo
    echo "===== $ns ====="
    ip -n "$ns" -br addr
    ip -n "$ns" route
  done
}

test_wan() {
  echo "r1/wan0 -> 10.0.0.100"
  ip netns exec r1 ping -I wan0 -c 2 10.0.0.100 || true
  echo
  echo "r2/wan0 -> 10.0.0.100"
  ip netns exec r2 ping -I wan0 -c 2 10.0.0.100 || true
}

test_lan() {
  echo "先在r1、r2中启动你的Route程序"
  ip netns exec r1h2 ping -c 3 192.168.3.2 || true
  ip netns exec r1h2 ping -c 3 192.168.4.2 || true
  ip netns exec r2h2 ping -c 3 192.168.3.2 || true
}

test_nat() {
  echo "两个192.168.2.2同时访问10.0.0.100"
  ip netns exec r1h2 ping -c 4 10.0.0.100 > /tmp/r1_nat.log 2>&1 & p1=$!
  ip netns exec r2h2 ping -c 4 10.0.0.100 > /tmp/r2_nat.log 2>&1 & p2=$!
  wait "$p1" || true
  wait "$p2" || true
  echo "===== r1 NAT ====="; cat /tmp/r1_nat.log
  echo "===== r2 NAT ====="; cat /tmp/r2_nat.log
  rm -f /tmp/r1_nat.log /tmp/r2_nat.log
}

capture_public() {
  echo "正确SNAT时应看到 10.0.0.1 和 10.0.0.2，不能看到192.168.2.2"
  ip netns exec "$PUBLIC_NS" tcpdump -i eth0 -nn -e -vv 'arp or icmp'
}

capture_router() {
  local r="${1:-}"
  [[ "$r" == "r1" || "$r" == "r2" ]] || { echo "用法: $0 capture-router r1|r2"; exit 1; }
  ip netns exec "$r" tcpdump -i any -nn -e -vv 'arp or icmp'
}

exec_ns() {
  local ns="${1:-}"; shift || true
  [[ -n "$ns" && $# -gt 0 ]] || { echo "用法: $0 exec <namespace> <命令>"; exit 1; }
  ip netns exec "$ns" "$@"
}

usage() {
  cat <<USAGE
用法：
  sudo $0 create
  sudo $0 show
  sudo $0 test-wan
  sudo $0 test-lan
  sudo $0 test-nat
  sudo $0 capture-public
  sudo $0 capture-router r1
  sudo $0 capture-router r2
  sudo $0 exec r1 ./Route
  sudo $0 exec r2 ./Route
  sudo $0 delete
USAGE
}

main() {
  need_root
  case "${1:-}" in
    create) create_lab ;;
    show) show_lab ;;
    test-wan) test_wan ;;
    test-lan) test_lan ;;
    test-nat) test_nat ;;
    capture-public) capture_public ;;
    capture-router) capture_router "${2:-}" ;;
    exec) shift; exec_ns "$@" ;;
    delete) delete_lab ;;
    *) usage; exit 1 ;;
  esac
}

main "$@"