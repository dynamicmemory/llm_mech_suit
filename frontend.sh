#!/bin/bash

export PYTHONPATH="$PWD/build/python"
uvicorn app.main:app --reload --app-dir python
