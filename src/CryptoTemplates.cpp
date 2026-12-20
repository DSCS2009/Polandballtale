// Explicit instantiations for the Crypto++ subset linked into this game.
// Use the upstream dll.cpp convention, limited to the headers we need.
#define CRYPTOPP_MANUALLY_INSTANTIATE_TEMPLATES
#define CRYPTOPP_DEFAULT_NO_DLL
#include <aes.h>
#include <gcm.h>
#include <modes.h>
#include <mqueue.h>
#include <nbtheory.h>
#include <modarith.h>
#include <osrng.h>
#include <randpool.h>
#include <sha.h>
#include <iterhash.h>
