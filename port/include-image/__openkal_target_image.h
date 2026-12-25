/* The ok image's mark, for a header this package installs.
 *
 * This directory is on the include line of the rows of an ok image only (mcpp.toml,
 * `cfg(os = "openkal")`), so a consumer's compile for one finds this file and every
 * other compile does not. An installed header asks
 * `__has_include(<__openkal_target_image.h>)`: the manifest states the target, and
 * the triple of an image names none. */
#ifndef OPENKAL_TARGET_IMAGE
#define OPENKAL_TARGET_IMAGE 1
#endif
