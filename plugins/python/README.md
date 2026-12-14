# Python extension starter

The intended Python entry point is a module with a top-level `register(nwras)` function and an optional `unregister(nwras)` function.

Example:

```python
def register(nwras):
    nwras.log.info("Hello from my extension")
    # Future API example:
    # nwras.commands.register("example.hello", hello, label="Say Hello")

def unregister(nwras):
    nwras.log.info("Extension unloaded")
```

The `nwras` object above is a proposed host API. It is **not implemented in the current application yet**. Do not assume this script can be loaded until the Python runtime and API bridge have been added.

Python extensions execute code and are not automatically sandboxed. Only install scripts from publishers you trust.
