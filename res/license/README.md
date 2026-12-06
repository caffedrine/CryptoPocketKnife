# License root keys

License files are checked with the public root key embedded in the executable (`qlicense_embed_root_keys`, see
`libs/QBaseLibs/QLicense/README.md`). CMake picks the key like this:

| Build | Key embedded |
|---|---|
| `root_key.spki.der` present | the real key (configure fails if it is a copy of the demo key) |
| Debug, no real key | `demo_only_root_key.spki.der` |
| Release, no real key | none: a warning, and the build refuses every license |

## Demo key

`demo_only_root_key.pem` / `demo_only_root_key.spki.der` is a P-256 pair for development only. Its private key is in
the repository on purpose, so anyone can sign test licenses: never use it for a released build.

## Real key

Make it once, keep the private key offline (never commit it, `.gitignore` keeps `root_key.pem` out), and put only the
public key here:

```sh
openssl ecparam -name prime256v1 -genkey -noout -out root_key.pem         # private: keep it offline
openssl pkey -in root_key.pem -pubout -outform DER -out root_key.spki.der # public: goes into the application
```
