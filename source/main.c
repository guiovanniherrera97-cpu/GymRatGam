name: build
on: [push, workflow_dispatch]
jobs:
  nds:
    runs-on: ubuntu-latest
    container: devkitpro/devkitarm:latest
    steps:
      - uses: actions/checkout@v4
      - run: |
          cp -r /opt/devkitpro/examples/nds/templates/arm9 app
          rm -rf app/source/* && cp source/main.c app/source/
          sed -i 's/-lnds9/-lfat -lnds9/' app/Makefile
          grep -q lfat app/Makefile
          make -C app && cp app/*.nds gymrat.nds
      - uses: actions/upload-artifact@v4
        with: {name: gymrat, path: gymrat.nds}
