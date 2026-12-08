all:
	vita-libs-gen nids.yml out
	$(MAKE) -C out

clean:
	$(RM) -r out

install: all
	cp out/SceLibFios2_stub.a ./
	cp out/SceLibFios2_stub_weak.a ./
