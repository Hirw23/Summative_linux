from setuptools import setup, Extension

module = Extension(
    "temperature_ext",
    sources=["temperature_ext.c"]
)

setup(
    name="temperature_ext",
    version="1.0",
    description="Fast C-based temperature statistics extension",
    ext_modules=[module]
)

