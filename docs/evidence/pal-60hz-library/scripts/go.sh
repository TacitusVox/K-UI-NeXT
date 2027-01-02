# go.sh NNN TAG [changes..] : quick US run with the listed changes, then the chain where it stops
n=$1;t=$2;shift 2
cd /tmp/eu
PADS="${PADS:-9000:3 11000:0 13000:3 15000:0 17000:3 19000:0 21000:8 23000:3}" SECS=${SECS:-14} W=${W:-60} H=${H:-12} ./step.sh N $n $t "${BR:-}" "$@" | cut -c1-260
python3 stuck.py $t N $n | cut -c1-500
