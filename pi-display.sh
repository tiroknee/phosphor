#!/bin/sh
# Read-only display inventory for Raspberry Pi OS Lite.
export LC_ALL=C
grep '^PRETTY_NAME=' /etc/os-release
uname -rm
if [ -r /proc/device-tree/model ]; then
    tr -d '\000' < /proc/device-tree/model
    echo
fi

echo 'Connected displays and advertised modes'
for output in /sys/class/drm/card*-*; do
    [ -r "$output/status" ] || continue
    [ "$(cat "$output/status")" = connected ] || continue
    echo "${output##*/}"
    cat "$output/enabled"
    sort -u "$output/modes"
done

echo 'Display pipeline'
if command -v kmsprint >/dev/null; then
    kmsprint
elif command -v modetest >/dev/null; then
    modetest -M vc4 -p | sed -n '/^CRTCs:/,/^Planes:/p'
else
    echo 'Active refresh rate unavailable'
fi
for fb in /sys/class/graphics/fb*; do
    [ -r "$fb/virtual_size" ] || continue
    echo "Framebuffer ${fb##*/} virtual size"
    cat "$fb/virtual_size"
done

echo 'SDL libraries'
dpkg-query -W -f='${db:Status-Abbrev} ${Package} ${Version}\n' 'libsdl[23]*' 2>/dev/null | grep '^ii'
/sbin/ldconfig -p | grep -Ei 'libSDL[23][.-]'
echo 'Graphics devices'
ls -l /dev/dri/card* /dev/dri/render* 2>/dev/null || echo 'No DRM device nodes found'
