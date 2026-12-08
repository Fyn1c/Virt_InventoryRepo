FROM docker:27-dind

RUN apk add --no-cache bash curl libc6-compat


RUN curl -LO "https://dl.k8s.io/release/$(curl -L -s https://dl.k8s.io/release/stable.txt)/bin/linux/amd64/kubectl" \
    && install -o root -g root -m 0755 kubectl /usr/local/bin/kubectl \
    && rm kubectl

RUN curl -Lo minikube https://storage.googleapis.com/minikube/releases/latest/minikube-linux-amd64 \
    && chmod +x minikube \
    && mkdir -p /usr/local/bin/ \
    && install minikube /usr/local/bin/ \
    && rm minikube

WORKDIR /app


COPY . .

RUN chmod +x entrypoint.sh

EXPOSE 30000

ENTRYPOINT ["/app/entrypoint.sh"]