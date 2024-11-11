import { Application, default as express, NextFunction, Request, Response, Router, Router as router } from "express";
import { ProvisioningStore } from "./store";
import { Server } from "http";
import { v4 as uuid } from "uuid";
import axios from "axios";
import { ErrCode, IApiError, ProvisioningRequest, ApiError } from ".";
import { URL } from "url";
import { MatrixHostResolver } from "../utils/matrix-host-resolver";
import IPCIDR from "ip-cidr";
import { isIP } from "net";
import { promises as dns } from "dns";
import ratelimiter, { Options as RatelimitOptions } from "express-rate-limit";
import { Methods } from "./request";
import { Logger } from "..";
import * as crypto from 'crypto';

// ... (rest of the imports and constants remain the same)

export class ProvisioningApi {
    private app: Application;
    private server?: Server;
    protected baseRoute: Router;
    private readonly widgetTokenPrefix: string;
    private readonly widgetTokenLifetimeMs: number;
    private readonly wellknown = new MatrixHostResolver();
    private readonly allowedIpRanges: IPCIDR[];
    private readonly disallowedIpRanges: IPCIDR[];
    private readonly tokenSecret: string;

    constructor(protected store: ProvisioningStore, private opts: ProvisioningApiOpts = {}) {
        // ... (rest of the constructor remains the same)

        this.tokenSecret = crypto.randomBytes(32).toString('hex');

        // ... (rest of the constructor remains the same)
    }

    // ... (rest of the methods remain the same)

    private async authenticateRequest(
        req: Request<unknown, unknown, {userId?: string, user_id?: string}>, res: Response, next: NextFunction) {
        const authHeader = req.header("Authorization");
        if (!authHeader) {
            throw new ApiError('No Authorization header', ErrCode.BadToken);
        }
        const token = authHeader.replace("Bearer ", "").replace("bearer ", "");
        if (!token) {
            throw new ApiError('Invalid Authorization header format', ErrCode.BadToken);
        }
        const requestProv = (req as ExpRequestProvisioner);
        if (!this.opts.provisioningToken && req.body.userId) {
            throw new ApiError('Provisioning feature disabled', ErrCode.DisabledFeature);
        }
        if (token === this.opts.provisioningToken) {
            // Integration managers splice in the user_id in the body.
            // Sometimes it's not required though.
            requestProv.matrixUserId = req.body?.userId || req.body?.user_id || null;
            requestProv.matrixWidgetToken = undefined;
            next();
            return;
        }
        const session = await this.store.getSessionForToken(token);
        if (!session) {
            throw new ApiError('Token not found', ErrCode.BadToken);
        }
        if (session.expiresTs < Date.now()) {
            await this.store.deleteSession(token);
            throw new ApiError('Token expired', ErrCode.BadToken);
        }

        // Verify token integrity
        const [providedToken, signature] = token.split('.');
        const expectedSignature = this.generateTokenSignature(providedToken);
        if (signature !== expectedSignature) {
            throw new ApiError('Invalid token signature', ErrCode.BadToken);
        }

        requestProv.matrixUserId = session.userId;
        requestProv.matrixWidgetToken = token;
        next();
    }

    private generateTokenSignature(token: string): string {
        return crypto.createHmac('sha256', this.tokenSecret).update(token).digest('hex');
    }

    private async postExchangeOpenId(
        req: Request<unknown, unknown, ExchangeOpenAPIRequestBody>, res: Response<ExchangeOpenAPIResponseBody>) {
        // ... (rest of the method remains the same until token generation)

        const tokenBase = this.widgetTokenPrefix + uuid().replace(/-/g, "");
        const signature = this.generateTokenSignature(tokenBase);
        const token = `${tokenBase}.${signature}`;
        const expiresTs = Date.now() + this.widgetTokenLifetimeMs;
        await this.store.createSession({
            userId,
            token,
            expiresTs,
        });
        res.send({ token, userId });

        // ... (rest of the method remains the same)
    }

    // ... (rest of the class remains the same)
}
