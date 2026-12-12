<%@ WebHandler Language="C#" Class="CommentHandler" %>
using System;
using System.Web;
using System.Storage;
using Longblog;

// Takes comments from the comment agent only. GET hands out a nonce; POST carries the
// agent's quote and the comment (author, then text), and is refused unless the quote checks out.
public class CommentHandler : IHttpHandler
{
    public bool IsReusable { get { return true; } }

    public void ProcessRequest(HttpContext context)
    {
        if (context.Request.HttpMethod != "POST")
        {
            context.Response.ContentType = "application/octet-stream";
            context.Response.BinaryWrite(Attestation.NewNonce());
            return;
        }

        context.Response.ContentType = "text/plain";
        string refusal;
        byte[] data = Attestation.Check(Attestation.Body(context.Request), "lbcomment", out refusal);
        if (data == null)
        {
            context.Response.StatusCode = 403;
            context.Response.Write(refusal);
            return;
        }

        int at = 0;
        string author = Attestation.ReadText(data, ref at);
        string body = Attestation.ReadText(data, ref at);

        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            Folder home = Folder.GetRootFolder(ic).GetOneMemberWithName("LongblogWeb") as Folder;
            Comment comment = new Comment(home, "comment-" + DateTime.Now.Ticks);
            comment.Author = author;
            comment.Body = body;
            comment.Posted = DateTime.Now;
            comment.Agent = Attestation.Hex(Attestation.AgentDigest("lbcomment"));
            ic.Update();
        }
        context.Response.Write("Posted.");
    }
}
