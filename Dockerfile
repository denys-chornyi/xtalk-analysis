FROM gitlab.lrz.de:5005/clouda/tool-programs/tools-containers/gurobi:dev AS builder

WORKDIR /build/

COPY . .
RUN cmake .
RUN make all

FROM gitlab.lrz.de:5005/clouda/tool-programs/tools-containers/base:latest

COPY --from=builder /build/xtalk-analysis /usr/bin/xtalk-analysis

ENTRYPOINT ["xtalk-analysis"]
CMD []