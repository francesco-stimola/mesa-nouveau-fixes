/* Open the VA driver, create and destroy an H.264 decoder and close the
 * driver, again and again on the same DRM file. Before "nouveau/drm: delete
 * the device object in nouveau_device_del" vaInitialize() can fail from the
 * second time on.
 *
 *   cc -o va-reopen va-reopen.c -lva -lva-drm
 *   LIBVA_DRIVERS_PATH=<dir> ./va-reopen [times]
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <va/va.h>
#include <va/va_drm.h>

static VAStatus create_decoder(VADisplay dpy)
{
   VAConfigID config;
   VAContextID context;
   VASurfaceID surfaces[4];
   VAStatus st;

   st = vaCreateConfig(dpy, VAProfileH264Main, VAEntrypointVLD, NULL, 0, &config);
   if (st != VA_STATUS_SUCCESS)
      return st;
   st = vaCreateSurfaces(dpy, VA_RT_FORMAT_YUV420, 1280, 720, surfaces, 4, NULL, 0);
   if (st == VA_STATUS_SUCCESS) {
      st = vaCreateContext(dpy, config, 1280, 720, VA_PROGRESSIVE, surfaces, 4, &context);
      if (st == VA_STATUS_SUCCESS)
         vaDestroyContext(dpy, context);
      vaDestroySurfaces(dpy, surfaces, 4);
   }
   vaDestroyConfig(dpy, config);
   return st;
}

int main(int argc, char **argv)
{
   int times = argc > 1 ? atoi(argv[1]) : 50;
   int fd = open("/dev/dri/renderD128", O_RDWR);
   int opened = 0, decoders = 0;

   if (fd < 0) {
      perror("open renderD128");
      return 1;
   }
   for (int i = 1; i <= times; i++) {
      VADisplay dpy = vaGetDisplayDRM(fd);
      int major, minor;
      VAStatus st = vaInitialize(dpy, &major, &minor);

      if (st == VA_STATUS_SUCCESS) {
         if (!opened++)
            printf("driver: %s\n", vaQueryVendorString(dpy));
         st = create_decoder(dpy);
         if (st == VA_STATUS_SUCCESS)
            decoders++;
         else
            printf("%d: decoder: %s\n", i, vaErrorStr(st));
      } else {
         printf("%d: vaInitialize: %s\n", i, vaErrorStr(st));
      }
      vaTerminate(dpy);
   }
   printf("opened %d of %d, decoders %d of %d\n", opened, times, decoders, times);
   close(fd);
   return opened == times && decoders == times ? 0 : 2;
}
