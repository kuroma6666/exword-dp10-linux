#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# USB gadget Ethernet (CDC ECM, usb0): fixed address for the two-node
# link to the USB host. The host side is expected at 192.168.7.1.
# This is for the experimental opt-in kernel option
# CONFIG_SH_DP10_USB_ETH (default off, not confirmed on the real
# device). Without a USB device controller there is nothing to do,
# so exit at once instead of waiting: a kernel built without the
# option boots exactly as before.
[ -d /sys/class/udc ] || exit 0
[ -n "$(ls /sys/class/udc 2>/dev/null)" ] || exit 0
# Runs in the background so boot is not delayed when no cable is in.
(
	for i in $(seq 1 30); do
		[ -e /sys/class/net/usb0 ] && break
		sleep 1
	done
	[ -e /sys/class/net/usb0 ] || exit 0
	ifconfig usb0 192.168.7.2 netmask 255.255.255.0 up
	route add default gw 192.168.7.1 2>/dev/null
	echo "nameserver 192.168.7.1" > /etc/resolv.conf
	echo "usb0: 192.168.7.2 (USB host at 192.168.7.1)"
) &
