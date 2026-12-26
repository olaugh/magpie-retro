/* winlist PID...: for each process, how many windows it has on the Mac desktop
 * (shown or hidden) and whether it is an app with a Dock icon or the focus.
 * Reads the window list only; takes no picture. The first line counts all
 * windows, to show that the list itself could be read.
 * clang winlist.m -framework AppKit -o winlist */
#import <AppKit/AppKit.h>
int main(int argc, char **argv)
{
	@autoreleasepool {
		NSArray *all = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionAll, kCGNullWindowID));
		printf("all windows %lu\n", (unsigned long)all.count);
		for (int i = 1; i < argc; i++) {
			int pid = atoi(argv[i]), n = 0;
			for (NSDictionary *w in all)
				n += [w[(id)kCGWindowOwnerPID] intValue] == pid;
			NSRunningApplication *a = [NSRunningApplication runningApplicationWithProcessIdentifier:pid];
			printf("pid %d windows %d app %s focus %s\n", pid, n,
			       !a ? "no" : a.activationPolicy == NSApplicationActivationPolicyRegular ? "dock" : "background",
			       a.active ? "yes" : "no");
		}
	}
	return 0;
}
