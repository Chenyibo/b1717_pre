#!/bin/bash
NAMESPACE="${1:-codebase_b1717_app}"
docker build -t "$NAMESPACE" .