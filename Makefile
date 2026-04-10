-include nemu/Makefile.git

default:
	@echo "Please run 'make' under any subprojects to compile."
 
clean:
	-$(MAKE) -C nemu clean
	-$(MAKE) -C nexus-am clean
	-$(MAKE) -C nanos-lite clean
	-$(MAKE) -C navy-apps clean

submit: clean
	git gc
	cd .. && tar cj $(shell basename `pwd`) > $(STU_ID).tar.bz2

count:
	@echo "=== 含空行 ==="
	@find nemu/ \( -name "*.c" -o -name "*.h" \) | xargs wc -l
	@echo "=== 除空行之外 ==="
	@find nemu/ \( -name "*.c" -o -name "*.h" \) | xargs cat | grep -v "^[[:space:]]*$$" | wc -l


.PHONY: default clean submit
