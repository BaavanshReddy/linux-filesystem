#!/bin/bash
echo "=== Linux Filesystem Simulator - Portfolio Demo ==="
echo ""
echo "Building..."
make clean > /dev/null 2>&1
make > /dev/null 2>&1
echo "Build complete!"
echo ""
echo "=== Running Interactive Demo ==="
cat << 'CMDS' | ./filesystem
mkdir /home
mkdir /home/user
touch /home/user/resume.txt
write /home/user/resume.txt "CS Student Portfolio"
chmod 644 /home/user/resume.txt
ls -l /home/user
tree /
stat /home/user/resume.txt
save demo.fs
exit
CMDS
echo ""
echo "=== Verifying Persistence ==="
ls -lh demo.fs
echo ""
echo "=== Project Structure ==="
find src -type f | sort
echo ""
echo "=== Test Complete ==="
