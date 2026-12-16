# iotcored PKCS#11 recovery test

Checks that iotcored connects to AWS IoT Core after a PKCS#11 read of the device
certificate fails once. Before the fix, the PKCS#11 provider cached the failed
certificate object, and iotcored kept failing with
`Failed to extract certificate.` until it was restarted.

The test uses SoftHSM as the token and `pkcs11-fault-wrapper`, a PKCS#11 module
built with this test that forwards calls to SoftHSM and fails selected calls on
demand. No hardware is needed.

## Requirements

- SoftHSM 2 (`softhsm2`), OpenSC `pkcs11-tool` (`opensc`)
- The OpenSSL PKCS#11 provider (`pkcs11prov.so`)
- p11-kit development headers, needed to build `pkcs11-fault-wrapper`
- A device certificate and EC private key for a thing in your account, and the
  AWS IoT data endpoint

Build with `-D BUILD_EXAMPLES=ON`. The test binary is
`iotcored-pkcs11-recovery-test` and the wrapper is `libpkcs11-fault-wrapper.so`.

## Setup

1. Create a token and import the key and certificate:

   ```sh
   export SOFTHSM2_CONF=$PWD/softhsm2.conf
   mkdir -p tokens && echo "directories.tokendir = $PWD/tokens" > $SOFTHSM2_CONF
   softhsm2-util --init-token --free --label MCHP --pin 1234 --so-pin 1234
   openssl pkey -in device.key -outform DER -out key.der
   openssl x509 -in device.pem -outform DER -out cert.der
   M=/usr/lib/softhsm/libsofthsm2.so
   pkcs11-tool --module $M --login --pin 1234 --write-object key.der \
     --type privkey --id 01 --label device
   pkcs11-tool --module $M --login --pin 1234 --write-object cert.der \
     --type cert --id 01 --label device
   ```

2. Create an OpenSSL config that loads the provider through the wrapper, and
   point `OPENSSL_CONF` at it:

   ```ini
   openssl_conf = openssl_init
   [openssl_init]
   providers = provider_sect
   [provider_sect]
   default = default_sect
   pkcs11 = pkcs11_sect
   [default_sect]
   activate = 1
   [pkcs11_sect]
   identity = pkcs11prov
   module = /path/to/pkcs11prov.so
   pkcs11_module = /path/to/libpkcs11-fault-wrapper.so
   pin = 1234
   activate = 1
   ```

3. Configure iotcored with `pkcs11:token=MCHP;object=device;type=cert` as the
   certificate and `pkcs11:token=MCHP;object=device;type=private` as the key.

## Run

```sh
export FAULT_PKCS11_MODULE=/usr/lib/softhsm/libsofthsm2.so
export FAULT_CERT_READ_FILE=$PWD/fail-cert-read
touch $FAULT_CERT_READ_FILE      # certificate reads fail while this exists
# start iotcored with this environment
sleep 5; rm $FAULT_CERT_READ_FILE # the token is healthy again
iotcored-pkcs11-recovery-test aws_iot_mqtt 600
```

The test exits 0 and logs `PASS: iotcored connected.` once iotcored reports an
MQTT connection. It exits 1 if that does not happen within the timeout (600
seconds here; the reconnect backoff can wait up to 5 minutes between attempts).
The first argument is iotcored's core-bus interface name.

To check signing failures instead, set `FAULT_SIGN_FILE` and create that file in
place of `FAULT_CERT_READ_FILE`.
