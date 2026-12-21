.PHONY: test-task-output test-task-wait test-task-shortcuts test-break
test: test-task-output test-task-wait test-task-shortcuts

test-task-output: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --task-output "$(QEMU)" $<
	$(BOOT_TEST) --desktop-hooks "$(QEMU)" $<

test-task-wait: $(DOC_CALLBACKS_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --task-wait "$(QEMU)" $<
	$(BOOT_TEST) --task-wait-smp "$(QEMU)" $<

test-task-shortcuts: $(TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --task-shortcuts "$(QEMU)" $<

test-break: $(BREAK_TEST_ISO) $(BOOT_TEST)
	$(BOOT_TEST) --break "$(QEMU)" $<
