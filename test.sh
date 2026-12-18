#!/bin/bash
BASE_FOLDER="$HOME/tests"
DISK_ABUSE_FOLDER="$BASE_FOLDER/diskabuse"
DISK1="$DISK_ABUSE_FOLDER/disk1"
DISK2="$DISK_ABUSE_FOLDER/disk2"

HIGHENTROPY_FOLDER="$BASE_FOLDER/highentropy"
ENT1="$HIGHENTROPY_FOLDER/ent1"
ENT2="$HIGHENTROPY_FOLDER/ent2"
TEST_FILE="test.txt"

# Create test folders in $HOME/tests
if [ "$1" = "init" ]; then
	if [ -d "$BASE_FOLDER" ]; then
		echo "$BASE_FOLDER already exists"
		exit 1
	fi
	for folder in "$DISK1" "$DISK2" "$ENT1" "$ENT2"; do
		if [ ! -d "$folder" ]; then
			mkdir -p "$folder"
		fi
	done
	echo "Hello World!" > "$DISK1/$TEST_FILE"
	echo "Hello World!" > "$DISK2/$TEST_FILE"

	head -c 50000 < /dev/zero | tr '\0' 'A' > "$ENT1/$TEST_FILE"
	head -c 50000 < /dev/zero | tr '\0' 'A' > "$ENT2/$TEST_FILE"

# Test read abuse
elif [ "$1" = "read" ]; then
	for ((i=0; i < 20; i++)); do
		cat "$DISK1/$TEST_FILE"
		cat "$DISK2/$TEST_FILE"
	done

# Test file encryption
elif [ "$1" = "encrypt" ]; then
	if ! command -v openssl >/dev/null 2>&1; then
		echo "OpenSSL is not installed"
		exit 1
	fi
	for folder in "$ENT1" "$ENT2"; do
		openssl enc -aes-256-cbc -salt -in "$folder/$TEST_FILE" -out "$folder/${TEST_FILE}.enc" -k "testpassword" > /dev/null 2>&1
	done

# Delete test folder
elif [ "$1" = "delete" ]; then
	rm -rf $BASE_FOLDER
else
	echo "Provide 1 argument (init, read, encrypt, delete)"
	exit 1
fi
