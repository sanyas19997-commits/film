FROM python:3.13-slim

WORKDIR /app
RUN apt-get update && apt-get install -y --no-install-recommends curl jq sqlite3 libzstd1 libssl3t64 openssl openssl-provider-legacy passwd login.defs ffmpeg g++ libfreetype6-dev libpng-dev fonts-dejavu-core fonts-liberation && \
    rm -rf /var/lib/apt/lists/* /var/log/apt /var/log/dpkg.log /var/cache/ldconfig/aux-cache
RUN python -m pip install --no-cache-dir pip==26.3
COPY requirements.txt* ./
RUN --mount=type=cache,target=/root/.cache/pip \
  if [ -f requirements.txt ]; then pip install -r requirements.txt; fi
COPY --link . .
VOLUME ["alfales-dqlalk"]

CMD ["python", "./script.py"]
