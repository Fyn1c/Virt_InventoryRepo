FROM docker:27-dind

ARG TARGETARCH
ARG KUBECTL_VERSION=v1.37.4
ARG MINIKUBE_VERSION=v1.39.0

RUN apk add --no-cache bash curl libc6-compat ca-certificates

# Установка kubectl под архитектуру целевой сборки
RUN set -eux; \
    case "${TARGETARCH}" in \
        amd64|arm64) ;; \
        *) echo "Unsupported architecture: ${TARGETARCH}" >&2; exit 1 ;; \
    esac; \
    curl -fsSL \
        "https://dl.k8s.io/release/${KUBECTL_VERSION}/bin/linux/${TARGETARCH}/kubectl" \
        -o /usr/local/bin/kubectl; \
    chmod +x /usr/local/bin/kubectl

# Установка Minikube под архитектуру целевой сборки
RUN curl -fsSL \
    "https://github.com/kubernetes/minikube/releases/download/${MINIKUBE_VERSION}/minikube-linux-${TARGETARCH}"  \
    -o /usr/local/bin/minikube \
    && chmod +x /usr/local/bin/minikube


WORKDIR /app

COPY . .

RUN chmod +x entrypoint.sh

EXPOSE 30000

ENTRYPOINT ["/app/entrypoint.sh"]